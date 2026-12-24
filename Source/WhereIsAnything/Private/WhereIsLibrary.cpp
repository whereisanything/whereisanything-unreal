#include "WhereIsLibrary.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "GenericPlatform/GenericPlatformHttp.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	TSharedPtr<FJsonObject> ReadObject(const FString& Json)
	{
		TSharedPtr<FJsonObject> Object;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
		return FJsonSerializer::Deserialize(Reader, Object) ? Object : nullptr;
	}

	// GeoJSON nests lines at a depth that depends on the type: go down until a list of positions.
	void ReadLines(const TArray<TSharedPtr<FJsonValue>>& Node, TArray<FWhereIsLine>& Lines)
	{
		const TArray<TSharedPtr<FJsonValue>>* First = nullptr;
		if (Node.Num() == 0 || !Node[0]->TryGetArray(First) || First->Num() == 0)
		{
			return;
		}
		const bool bPositions = (*First)[0]->Type == EJson::Number;
		FWhereIsLine Line;
		for (const TSharedPtr<FJsonValue>& Value : Node)
		{
			const TArray<TSharedPtr<FJsonValue>>* Child = nullptr;
			if (!Value->TryGetArray(Child))
			{
				continue;
			}
			if (!bPositions)
			{
				ReadLines(*Child, Lines);
			}
			else if (Child->Num() >= 2)
			{
				Line.Points.Add(FVector2D((*Child)[0]->AsNumber(), (*Child)[1]->AsNumber()));
			}
		}
		if (bPositions)
		{
			Lines.Add(Line);
		}
	}

	FWhereIsPlace ReadPlace(const FJsonObject& Object)
	{
		FWhereIsPlace Place;
		Object.TryGetStringField(TEXT("name"), Place.Name);
		Object.TryGetNumberField(TEXT("lat"), Place.Latitude);
		Object.TryGetNumberField(TEXT("lon"), Place.Longitude);
		Object.TryGetStringField(TEXT("kind"), Place.Kind);
		Object.TryGetStringField(TEXT("country"), Place.Country);
		Object.TryGetStringField(TEXT("osm"), Place.Osm);
		Object.TryGetStringField(TEXT("address"), Place.Address);
		Object.TryGetStringField(TEXT("opening_hours"), Place.OpeningHours);
		Object.TryGetStringField(TEXT("phone"), Place.Phone);
		Object.TryGetStringField(TEXT("website"), Place.Website);

		const TSharedPtr<FJsonObject>* Geometry = nullptr;
		if (Object.TryGetObjectField(TEXT("geometry"), Geometry))
		{
			(*Geometry)->TryGetStringField(TEXT("type"), Place.GeometryType);
			const TArray<TSharedPtr<FJsonValue>>* Coordinates = nullptr;
			if ((*Geometry)->TryGetArrayField(TEXT("coordinates"), Coordinates))
			{
				ReadLines(*Coordinates, Place.Lines);
			}
		}
		return Place;
	}
}

FWhereIsAnswer UWhereIsLibrary::Parse(const FString& Json)
{
	FWhereIsAnswer Answer;
	const TSharedPtr<FJsonObject> Body = ReadObject(Json);
	if (!Body.IsValid())
	{
		Answer.Error = TEXT("The service sent an answer that is not JSON.");
		return Answer;
	}
	Body->TryGetStringField(TEXT("error"), Answer.Error);
	Body->TryGetBoolField(TEXT("found"), Answer.bFound);
	Body->TryGetStringField(TEXT("confidence"), Answer.Confidence);
	Body->TryGetStringField(TEXT("type"), Answer.Type);
	Body->TryGetStringField(TEXT("note"), Answer.Note);
	Body->TryGetStringField(TEXT("attribution"), Answer.Attribution);

	const TArray<TSharedPtr<FJsonValue>>* Results = nullptr;
	if (Body->TryGetArrayField(TEXT("results"), Results))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Results)
		{
			const TSharedPtr<FJsonObject>* Result = nullptr;
			if (Value->TryGetObject(Result))
			{
				Answer.Places.Add(ReadPlace(**Result));
			}
		}
	}
	return Answer;
}

void UWhereIsLibrary::WhereIs(const FString& Question, const FString& Country, bool bShapes, const FString& ApiKey, TFunction<void(const FWhereIsAnswer&)> OnDone)
{
	FString Url = TEXT("https://whereisanything.com/v1/where?q=") + FGenericPlatformHttp::UrlEncode(Question);
	if (!Country.IsEmpty())
	{
		Url += TEXT("&country=") + FGenericPlatformHttp::UrlEncode(Country);
	}
	if (!bShapes)
	{
		Url += TEXT("&geometry=0");
	}

	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(Url);
	Request->SetVerb(TEXT("GET"));
	Request->SetHeader(TEXT("User-Agent"), TEXT("whereisanything-unreal/0.1.0"));
	Request->SetTimeout(60.0f);
	if (!ApiKey.IsEmpty())
	{
		Request->SetHeader(TEXT("Authorization"), TEXT("Bearer ") + ApiKey);
	}
	Request->OnProcessRequestComplete().BindLambda(
		[OnDone = MoveTemp(OnDone)](FHttpRequestPtr, FHttpResponsePtr Response, bool bConnected)
		{
			FWhereIsAnswer Answer;
			if (!bConnected || !Response.IsValid())
			{
				Answer.Error = TEXT("The service could not be reached.");
				OnDone(Answer);
				return;
			}
			Answer = Parse(Response->GetContentAsString());
			Answer.Status = Response->GetResponseCode();
			if (Answer.Status != 200)
			{
				Answer.bFound = false;
				Answer.RetryAfter = FCString::Atoi(*Response->GetHeader(TEXT("Retry-After")));
				if (Answer.Error.IsEmpty())
				{
					Answer.Error = FString::Printf(TEXT("The service answered with status %d."), Answer.Status);
				}
			}
			OnDone(Answer);
		});
	Request->ProcessRequest();
}

FVector UWhereIsLibrary::ToWorld(double Latitude, double Longitude, double OriginLatitude, double OriginLongitude)
{
	constexpr double CentimetresPerDegree = 11131949.0; // Earth's equator, 40 075 017 m, over 360
	double East = Longitude - OriginLongitude;
	if (East > 180.0)
	{
		East -= 360.0;
	}
	else if (East < -180.0)
	{
		East += 360.0;
	}
	return FVector(
		(Latitude - OriginLatitude) * CentimetresPerDegree,
		East * CentimetresPerDegree * FMath::Cos(FMath::DegreesToRadians(OriginLatitude)),
		0.0);
}

UWhereIsAsync* UWhereIsAsync::WhereIs(UObject* WorldContextObject, const FString& Question, const FString& Country, bool bShapes, const FString& ApiKey)
{
	UWhereIsAsync* Action = NewObject<UWhereIsAsync>();
	Action->AskedQuestion = Question;
	Action->AskedCountry = Country;
	Action->bWithShapes = bShapes;
	Action->UsedApiKey = ApiKey;
	Action->RegisterWithGameInstance(WorldContextObject);
	return Action;
}

void UWhereIsAsync::Activate()
{
	TWeakObjectPtr<UWhereIsAsync> Weak(this);
	UWhereIsLibrary::WhereIs(AskedQuestion, AskedCountry, bWithShapes, UsedApiKey, [Weak](const FWhereIsAnswer& Answer)
	{
		UWhereIsAsync* Action = Weak.Get();
		if (!Action)
		{
			return; // the game ended meanwhile
		}
		if (!Answer.Error.IsEmpty())
		{
			Action->Failed.Broadcast(Answer);
		}
		else if (Answer.bFound)
		{
			Action->Found.Broadcast(Answer);
		}
		else
		{
			Action->NotFound.Broadcast(Answer);
		}
		Action->SetReadyToDestroy();
	});
}
