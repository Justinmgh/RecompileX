# recompiler

## add Functional

- [LiveContainerTweaks](../../../core/recompiler/player/LiveContainerTweaks.hpp) (iOS player) - The fallback after TweakLoader clears `LC_GLOBAL_TWEAKS_FOLDER` is `LC_HOME_PATH/Documents/Tweaks`, the global Tweaks folder of LiveContainer's private apps. Shared apps keep theirs in the app group, which is not found, so they fall back to importing the IPA. Closes when: the app group path that LiveContainer exposes is read too, and a shared app is tested.
