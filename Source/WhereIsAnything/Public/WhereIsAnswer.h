#pragma once

#include "CoreMinimal.h"
#include "WhereIsAnswer.generated.h"

/** One line of a shape. X is the longitude and Y the latitude, in degrees. */
USTRUCT(BlueprintType)
struct WHEREISANYTHING_API FWhereIsLine
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	TArray<FVector2D> Points;
};

USTRUCT(BlueprintType)
struct WHEREISANYTHING_API FWhereIsPlace
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	FString Name;

	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	double Latitude = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	double Longitude = 0;

	/** The OpenStreetMap tag, such as water=lake. */
	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	FString Kind;

	/** Two-letter code. */
	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	FString Country;

	/** The OpenStreetMap id, such as relation/2390533. */
	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	FString Osm;

	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	FString Address;

	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	FString OpeningHours;

	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	FString Phone;

	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	FString Website;

	/** GeoJSON type, such as Polygon. Empty when there is no shape. */
	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	FString GeometryType;

	/** The lines of the shape. For a polygon: its rings, holes included. */
	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	TArray<FWhereIsLine> Lines;
};

USTRUCT(BlueprintType)
struct WHEREISANYTHING_API FWhereIsAnswer
{
	GENERATED_BODY()

	/** false when nothing fits, and when the call failed: then Error is filled. */
	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	bool bFound = false;

	/** high, medium or none. */
	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	FString Confidence;

	/** What the question was read as, such as place or list. */
	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	FString Type;

	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	TArray<FWhereIsPlace> Places;

	/** Plain words on the limits of this answer. */
	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	FString Note;

	/** The credit to show with the result. */
	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	FString Attribution;

	/** Why the call failed. Empty when it did not. */
	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	FString Error;

	/** HTTP status, or 0 when there was no answer. */
	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	int32 Status = 0;

	/** Seconds to wait when a limit is reached, or 0. */
	UPROPERTY(BlueprintReadOnly, Category = "Where Is Anything")
	int32 RetryAfter = 0;
};
