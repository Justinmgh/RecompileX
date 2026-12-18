# recompiler

## add Functional

- [Player](../../../core/recompiler/player/Player.mm) (iOS player) - games added as files rely on LiveContainer signing `.dylib.disabled` files in its global Tweaks folder, which it does only when an app is opened from its own app list, only for private apps in the main LiveContainer, and through behaviour LiveContainer does not document for this use. A game added while RecompileX is open, or opened through a home-screen shortcut, can stay unsigned until the next launch from the list. Closes when: RecompileX can have a new game signed without depending on how it was opened.
- [Player](../../../core/recompiler/player/Player.mm) (iOS player) - outside LiveContainer the player cannot change its own bundle, so **Remove** only hides a packaged game; its code stays in the app until a RecompileX converted again replaces it, and RxProbe has no way to leave a game out of the IPA it builds. Closes when: a game can be dropped from the library IPA when converting.
