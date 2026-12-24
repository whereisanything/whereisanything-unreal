#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "WhereIsAnswer.h"
#include "WhereIsLibrary.generated.h"

UCLASS()
class WHEREISANYTHING_API UWhereIsLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** For C++. OnDone runs once, on the game thread, also when the call failed. */
	static void WhereIs(const FString& Question, const FString& Country, bool bShapes, const FString& ApiKey, TFunction<void(const FWhereIsAnswer&)> OnDone);

	/** Centimetres north (X) and east (Y) of an origin, on a flat ground. Good for a city or a lake, not for a country. */
	UFUNCTION(BlueprintPure, Category = "Where Is Anything")
	static FVector ToWorld(double Latitude, double Longitude, double OriginLatitude, double OriginLongitude);

	/** Reads the JSON of the service. */
	static FWhereIsAnswer Parse(const FString& Json);
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWhereIsDone, const FWhereIsAnswer&, Answer);

/** The Blueprint node "Where Is". */
UCLASS()
class WHEREISANYTHING_API UWhereIsAsync : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable)
	FWhereIsDone Found;

	UPROPERTY(BlueprintAssignable)
	FWhereIsDone NotFound;

	/** Read Error, Status and RetryAfter in the answer. */
	UPROPERTY(BlueprintAssignable)
	FWhereIsDone Failed;

	/**
	 * Finds a place, an address, a trail or a list of places from plain words.
	 * @param Country Optional two-letter code, for names that exist in many countries.
	 * @param bShapes Whether to get the outlines and lines.
	 * @param ApiKey Optional. Do not ship a key inside a game: players can read it.
	 */
	UFUNCTION(BlueprintCallable, Category = "Where Is Anything", meta = (BlueprintInternalUseOnly = "true", WorldContext = "WorldContextObject", AdvancedDisplay = "Country,bShapes,ApiKey"))
	static UWhereIsAsync* WhereIs(UObject* WorldContextObject, const FString& Question, const FString& Country = TEXT(""), bool bShapes = true, const FString& ApiKey = TEXT(""));

	virtual void Activate() override;

private:
	FString AskedQuestion;
	FString AskedCountry;
	FString UsedApiKey;
	bool bWithShapes = true;
};
