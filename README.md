# Where Is Anything for Unreal Engine

> **Experimental.** This plugin has not been compiled in Unreal Engine yet. If you try it, please tell us what happens in an issue.

Ask where anything is, in plain words, and get its position, outline or line: a place, an address, a trail, a list of shops. For Unreal Engine 5, in Blueprint and C++.

## Install

Clone this repository into the `Plugins` folder of your project, then open the project and let it build:

```
git clone https://github.com/whereisanything/whereisanything-unreal.git Plugins/WhereIsAnything
```

The project needs C++ support, because the plugin comes as source.

## Blueprint

Add the **Where Is** node, type a question such as `Lac d'Annecy`, and use the pins **Found**, **Not Found** and **Failed**. The answer holds `Places`; each has a name, a latitude, a longitude and `Lines`, the outline or the course.

**To World** turns a latitude and longitude into centimetres around an origin of your choice: X is north, Y is east.

## C++

Add `"WhereIsAnything"` to the dependencies of your module.

```cpp
#include "WhereIsLibrary.h"

UWhereIsLibrary::WhereIs(TEXT("Lac d'Annecy"), TEXT("fr"), true, TEXT(""), [](const FWhereIsAnswer& Answer)
{
	if (Answer.bFound)
	{
		UE_LOG(LogTemp, Display, TEXT("%s: %f, %f"), *Answer.Places[0].Name, Answer.Places[0].Latitude, Answer.Places[0].Longitude);
	}
});
```

## Limits and key

Without a key, each player's address has 60 questions per hour and 200 per day. A [free key](https://whereisanything.com/account) gives 600 and 3000. **Do not ship a key inside a game**, because players can read it. Use it in the editor or on your server.

When a call fails, `Error` says why, `Status` is the HTTP status and `RetryAfter` the seconds to wait.

## Good to know

- Read `Confidence` (`high`, `medium`, `none`). This is an early version and can return a wrong place. Do not use it for navigation or emergencies.
- Questions that need the web can take 15 seconds or more.
- Show the credit "© OpenStreetMap contributors" in your game.
- Calls carry the user agent `whereisanything-unreal/<version>`.

[Guide](https://whereisanything.com/integrations/unreal) · [API reference](https://whereisanything.com/docs) · [Terms](https://whereisanything.com/terms) · MIT licence
