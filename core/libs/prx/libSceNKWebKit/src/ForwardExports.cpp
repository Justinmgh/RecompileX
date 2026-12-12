#include "prx/libc/include/general/AsmMacros.hpp"

#if defined(__aarch64__)
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("JSRemoteInspectorDisableAutoStart")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector15RemoteInspector13startDisabledEv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("WKAccessibilityEnableEnhancedAccessibility")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore13AXObjectCache37setEnhancedUserInterfaceAccessibilityEb") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("WKContextGetApplicationCacheManager")
        "b " APS5_ASM_SYMBOL("WKWebsiteDataStoreGetDefaultDataStore") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("WKContextGetKeyValueStorageManager")
        "b " APS5_ASM_SYMBOL("WKWebsiteDataStoreGetDefaultDataStore") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("WKContextGetResourceCacheManager")
        "b " APS5_ASM_SYMBOL("WKWebsiteDataStoreGetDefaultDataStore") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("WKContextGetWebsiteDataStore")
        "b " APS5_ASM_SYMBOL("WKWebsiteDataStoreGetDefaultDataStore") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("WKUserMediaPermissionRequestAudioDeviceUIDs")
        "b " APS5_ASM_SYMBOL("WKMutableArrayCreate") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("WKUserMediaPermissionRequestVideoDeviceUIDs")
        "b " APS5_ASM_SYMBOL("WKMutableArrayCreate") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC11createErrorEPNS_14JSGlobalObjectENS_9ErrorTypeERKN3WTF6StringE")
        "b " APS5_ASM_SYMBOL("_ZN3JSC11createErrorEPNS_14JSGlobalObjectENS_22ErrorTypeWithExtensionERKN3WTF6StringE") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC12HeapCellTypeD0Ev")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC17DeferredWorkTimerD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN3JSC17DeferredWorkTimerD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC18GCActivityCallbackD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN3JSC14JSRunLoopTimerD1Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC19HeapSnapshotBuilderdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC19HeapSnapshotBuilderdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC19HeapSnapshotBuildernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC19HeapSnapshotBuildernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC22EdenGCActivityCallbackD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN3JSC14JSRunLoopTimerD1Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC22EdenGCActivityCallbackD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN3JSC14JSRunLoopTimerD1Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC22FullGCActivityCallbackD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN3JSC14JSRunLoopTimerD1Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC22FullGCActivityCallbackD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN3JSC14JSRunLoopTimerD1Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC32JSDestructibleObjectHeapCellTypeD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN3JSC12HeapCellTypeD1Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC32JSDestructibleObjectHeapCellTypeD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN3JSC12HeapCellTypeD1Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC4Yarr17RegularExpressiondaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC4Yarr17RegularExpressiondlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC4Yarr17RegularExpressionnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC4Yarr17RegularExpressionnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC6JSLock12DropAllLocksC1ERNS_2VME")
        "b " APS5_ASM_SYMBOL("_ZN3JSC6JSLock12DropAllLocksC1EPNS_2VME") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3JSC6JSLock12DropAllLocksC2ERNS_2VME")
        "b " APS5_ASM_SYMBOL("_ZN3JSC6JSLock12DropAllLocksC1EPNS_2VME") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3WTF9BitVector13OutOfLineBits7destroyEPS1_")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3WTF9MediaTimedaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3WTF9MediaTimedlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3WTF9MediaTimenaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN3WTF9MediaTimenwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore11EventRegionC1Ev")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore6RegionC2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore11EventRegionC2Ev")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore6RegionC2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore11MediaPlayerdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore11MediaPlayerdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore11MediaPlayernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore11MediaPlayernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore12ISOWebVTTCueD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore12ISOWebVTTCueD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore13MIMETypeCacheD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore13MIMETypeCacheD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore13MIMETypeCachedaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore13MIMETypeCachedlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore13MIMETypeCachenaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore13MIMETypeCachenwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore14SocketProviderD0Ev")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore14StaticNodeListdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore14StaticNodeListdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore14StaticNodeListnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore14StaticNodeListnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore15AsyncFileStreamdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore15AsyncFileStreamdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore15AsyncFileStreamnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore15AsyncFileStreamnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore16BlobRegistryImpldaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore16BlobRegistryImpldlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore16BlobRegistryImplnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore16BlobRegistryImplnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore16HTMLMediaElement15clearMediaCacheERKN3WTF6StringENS1_8WallTimeE")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore11MediaPlayer15clearMediaCacheERKN3WTF6StringENS1_8WallTimeE") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore16TrackPrivateBasedaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore16TrackPrivateBasedlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore16TrackPrivateBasenaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore16TrackPrivateBasenwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore17NowPlayingManagerdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore17NowPlayingManagerdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore17NowPlayingManagernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore17NowPlayingManagernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore17PageConsoleClientdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore17PageConsoleClientdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore17PageConsoleClientnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore17PageConsoleClientnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18CustomHeaderFieldsD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore18CustomHeaderFieldsD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18PlatformTimeRangesdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18PlatformTimeRangesdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18PlatformTimeRangesnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18PlatformTimeRangesnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18PrewarmInformationdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18PrewarmInformationdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18PrewarmInformationnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18PrewarmInformationnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18TextureMapperLayerdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18TextureMapperLayerdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18TextureMapperLayernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18TextureMapperLayernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore21MediaRecorderProviderD0Ev")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore21MediaRecorderProviderdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore21MediaRecorderProviderdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore21MediaRecorderProvidernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore21MediaRecorderProvidernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore22DefaultFilterOperationD0Ev")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore22EmptyFrameLoaderClientD0Ev")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore26ISOProtectionSchemeInfoBoxD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore26ISOProtectionSchemeInfoBoxD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore28InspectorFrontendClientLocal8SettingsD0Ev")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore28InspectorFrontendClientLocal8SettingsdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore28InspectorFrontendClientLocal8SettingsdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore28InspectorFrontendClientLocal8SettingsnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore28InspectorFrontendClientLocal8SettingsnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore30InspectorInstrumentationWebKit16interceptRequestERNS_14ResourceLoaderEON3WTF8FunctionIFvRKNS_15ResourceRequestEEEE")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore30InspectorInstrumentationWebKit24interceptRequestInternalERNS_14ResourceLoaderEON3WTF8FunctionIFvRKNS_15ResourceRequestEEEE") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore30InvertLightnessFilterOperationD0Ev")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore31BasicColorMatrixFilterOperationD0Ev")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore36ISOProtectionSystemSpecificHeaderBoxC1ERKS0_")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore36ISOProtectionSystemSpecificHeaderBoxC2ERKS0_") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore37BasicComponentTransferFilterOperationD0Ev")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore5Image12supportsTypeERKN3WTF6StringE")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore16MIMETypeRegistry24isSupportedImageMIMETypeERKN3WTF6StringE") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore6Path2DdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore6Path2DdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore6Path2DnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore6Path2DnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector14ConsoleMessagedaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector14ConsoleMessagedlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector14ConsoleMessagenaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector14ConsoleMessagenwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector14InspectorAgentdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector14InspectorAgentdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector14InspectorAgentnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector15RemoteInspectorD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector15RemoteInspectorD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector17BackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector17BackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector18InspectorHeapAgentdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector18InspectorHeapAgentdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector18InspectorHeapAgentnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector18InspectorHeapAgentnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector19InspectorAuditAgentdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector19InspectorAuditAgentdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector19InspectorAuditAgentnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector19InspectorAuditAgentnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector20CSSBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector20CSSBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector20DOMBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector20DOMBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector20InjectedScriptModuleD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector18InjectedScriptBaseD1Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector20InjectedScriptModuleD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector18InjectedScriptBaseD1Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector20InspectorTargetAgentdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector20InspectorTargetAgentdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector20InspectorTargetAgentnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector20InspectorTargetAgentnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21CSSFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21CSSFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21CSSFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21CSSFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21DOMFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21DOMFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21DOMFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21DOMFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21HeapBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21HeapBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21InjectedScriptManagerdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21InjectedScriptManagerdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21InjectedScriptManagernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21InjectedScriptManagernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21InspectorConsoleAgentdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21InspectorConsoleAgentdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21InspectorConsoleAgentnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21InspectorConsoleAgentnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21InspectorRuntimeAgentdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21InspectorRuntimeAgentdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21InspectorRuntimeAgentnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21InspectorRuntimeAgentnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21PageBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector21PageBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector22AuditBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector22AuditBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector22HeapFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector22HeapFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector22HeapFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector22HeapFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector22InspectorDebuggerAgentdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector22InspectorDebuggerAgentdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector22InspectorDebuggerAgentnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector22PageFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector22PageFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector22PageFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector22PageFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector22RemoteInspectionTargetD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector24RemoteControllableTargetD1Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector23CanvasBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector23CanvasBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector23TargetBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector23TargetBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector23WorkerBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector23WorkerBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24BrowserBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24BrowserBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24CanvasFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24CanvasFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24CanvasFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24CanvasFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24ConsoleBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24ConsoleBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24NetworkBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24NetworkBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24RuntimeBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24RuntimeBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24TargetFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24TargetFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24TargetFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24TargetFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24WorkerFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24WorkerFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24WorkerFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector24WorkerFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25BrowserFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25BrowserFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25BrowserFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25BrowserFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25ConsoleFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25ConsoleFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25ConsoleFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25ConsoleFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25DatabaseBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25DatabaseBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25DebuggerBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25DebuggerBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25NetworkFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25NetworkFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25NetworkFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25NetworkFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25RuntimeFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25RuntimeFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25RuntimeFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25RuntimeFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25TimelineBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector25TimelineBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26AnimationBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26AnimationBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26DatabaseFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26DatabaseFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26DatabaseFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26DatabaseFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26DebuggerFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26DebuggerFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26DebuggerFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26DebuggerFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26InspectorBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26InspectorBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26LayerTreeBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26LayerTreeBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26TimelineFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26TimelineFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26TimelineFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector26TimelineFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector27AnimationFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector27AnimationFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector27AnimationFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector27AnimationFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector27DOMStorageBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector27DOMStorageBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector27InspectorFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector27InspectorFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector27InspectorFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector27InspectorFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector27LayerTreeFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector27LayerTreeFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector27LayerTreeFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector27LayerTreeFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector28DOMDebuggerBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector28DOMDebuggerBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector28DOMStorageFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector28DOMStorageFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector28DOMStorageFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector28DOMStorageFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector28InspectorScriptProfilerAgentdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector28InspectorScriptProfilerAgentdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector28InspectorScriptProfilerAgentnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector28InspectorScriptProfilerAgentnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector31ScriptProfilerBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector31ScriptProfilerBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector32ScriptProfilerFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector32ScriptProfilerFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector32ScriptProfilerFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector32ScriptProfilerFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector33ApplicationCacheBackendDispatcherD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector33ApplicationCacheBackendDispatcherD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector34ApplicationCacheFrontendDispatcherdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector34ApplicationCacheFrontendDispatcherdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector34ApplicationCacheFrontendDispatchernaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN9Inspector34ApplicationCacheFrontendDispatchernwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZNK9Inspector15ScriptCallFrameeqERKS0_")
        "b " APS5_ASM_SYMBOL("_ZNK9Inspector15ScriptCallFrame7isEqualERKS0_") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore10JSDocument14finishCreationERN3JSC2VME")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore6JSNode14finishCreationERN3JSC2VME") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore11JSDOMWindowD1Ev")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore15JSDOMWindowBaseD1Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore11JSDOMWindowD2Ev")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore15JSDOMWindowBaseD1Ev") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore13JSHTMLElement14finishCreationERN3JSC2VME")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore9JSElement14finishCreationERN3JSC2VME") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore15JSSVGSVGElement14finishCreationERN3JSC2VME")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore9JSElement14finishCreationERN3JSC2VME") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore17FrameLoaderClientdaEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore17FrameLoaderClientdlEPv")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore17FrameLoaderClientnaEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore17FrameLoaderClientnwEm")
        "b " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore17JSHTMLLinkElement14finishCreationERN3JSC2VME")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore13JSHTMLElement14finishCreationERN3JSC2VME") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore17LibWebRTCProviderD0Ev")
        "b " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18JSHTMLImageElement14finishCreationERN3JSC2VME")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore13JSHTMLElement14finishCreationERN3JSC2VME") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18JSHTMLInputElement14finishCreationERN3JSC2VME")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore13JSHTMLElement14finishCreationERN3JSC2VME") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18JSHTMLMediaElement14finishCreationERN3JSC2VME")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore13JSHTMLElement14finishCreationERN3JSC2VME") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore18JSHTMLVideoElement14finishCreationERN3JSC2VME")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore18JSHTMLMediaElement14finishCreationERN3JSC2VME") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore19JSHTMLSelectElement14finishCreationERN3JSC2VME")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore13JSHTMLElement14finishCreationERN3JSC2VME") "\n");
__asm__(".p2align 2\n" APS5_ASM_FUNCTION("_ZN7WebCore9JSElement14finishCreationERN3JSC2VME")
        "b " APS5_ASM_SYMBOL("_ZN7WebCore6JSNode14finishCreationERN3JSC2VME") "\n");
#else
__asm__(APS5_ASM_FUNCTION("JSRemoteInspectorDisableAutoStart") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector15RemoteInspector13startDisabledEv") "\n");
__asm__(APS5_ASM_FUNCTION("WKAccessibilityEnableEnhancedAccessibility") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore13AXObjectCache37setEnhancedUserInterfaceAccessibilityEb") "\n");
__asm__(APS5_ASM_FUNCTION("WKContextGetApplicationCacheManager") "jmp " APS5_ASM_SYMBOL("WKWebsiteDataStoreGetDefaultDataStore") "\n");
__asm__(APS5_ASM_FUNCTION("WKContextGetKeyValueStorageManager") "jmp " APS5_ASM_SYMBOL("WKWebsiteDataStoreGetDefaultDataStore") "\n");
__asm__(APS5_ASM_FUNCTION("WKContextGetResourceCacheManager") "jmp " APS5_ASM_SYMBOL("WKWebsiteDataStoreGetDefaultDataStore") "\n");
__asm__(APS5_ASM_FUNCTION("WKContextGetWebsiteDataStore") "jmp " APS5_ASM_SYMBOL("WKWebsiteDataStoreGetDefaultDataStore") "\n");
__asm__(APS5_ASM_FUNCTION("WKUserMediaPermissionRequestAudioDeviceUIDs") "jmp " APS5_ASM_SYMBOL("WKMutableArrayCreate") "\n");
__asm__(APS5_ASM_FUNCTION("WKUserMediaPermissionRequestVideoDeviceUIDs") "jmp " APS5_ASM_SYMBOL("WKMutableArrayCreate") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC11createErrorEPNS_14JSGlobalObjectENS_9ErrorTypeERKN3WTF6StringE") "jmp " APS5_ASM_SYMBOL("_ZN3JSC11createErrorEPNS_14JSGlobalObjectENS_22ErrorTypeWithExtensionERKN3WTF6StringE") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC12HeapCellTypeD0Ev") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC17DeferredWorkTimerD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN3JSC17DeferredWorkTimerD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC18GCActivityCallbackD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN3JSC14JSRunLoopTimerD1Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC19HeapSnapshotBuilderdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC19HeapSnapshotBuilderdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC19HeapSnapshotBuildernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC19HeapSnapshotBuildernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC22EdenGCActivityCallbackD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN3JSC14JSRunLoopTimerD1Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC22EdenGCActivityCallbackD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN3JSC14JSRunLoopTimerD1Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC22FullGCActivityCallbackD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN3JSC14JSRunLoopTimerD1Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC22FullGCActivityCallbackD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN3JSC14JSRunLoopTimerD1Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC32JSDestructibleObjectHeapCellTypeD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN3JSC12HeapCellTypeD1Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC32JSDestructibleObjectHeapCellTypeD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN3JSC12HeapCellTypeD1Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC4Yarr17RegularExpressiondaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC4Yarr17RegularExpressiondlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC4Yarr17RegularExpressionnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC4Yarr17RegularExpressionnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC6JSLock12DropAllLocksC1ERNS_2VME") "jmp " APS5_ASM_SYMBOL("_ZN3JSC6JSLock12DropAllLocksC1EPNS_2VME") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3JSC6JSLock12DropAllLocksC2ERNS_2VME") "jmp " APS5_ASM_SYMBOL("_ZN3JSC6JSLock12DropAllLocksC1EPNS_2VME") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3WTF9BitVector13OutOfLineBits7destroyEPS1_") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3WTF9MediaTimedaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3WTF9MediaTimedlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3WTF9MediaTimenaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN3WTF9MediaTimenwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore11EventRegionC1Ev") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore6RegionC2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore11EventRegionC2Ev") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore6RegionC2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore11MediaPlayerdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore11MediaPlayerdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore11MediaPlayernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore11MediaPlayernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore12ISOWebVTTCueD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore12ISOWebVTTCueD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore13MIMETypeCacheD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore13MIMETypeCacheD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore13MIMETypeCachedaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore13MIMETypeCachedlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore13MIMETypeCachenaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore13MIMETypeCachenwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore14SocketProviderD0Ev") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore14StaticNodeListdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore14StaticNodeListdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore14StaticNodeListnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore14StaticNodeListnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore15AsyncFileStreamdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore15AsyncFileStreamdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore15AsyncFileStreamnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore15AsyncFileStreamnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore16BlobRegistryImpldaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore16BlobRegistryImpldlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore16BlobRegistryImplnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore16BlobRegistryImplnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore16HTMLMediaElement15clearMediaCacheERKN3WTF6StringENS1_8WallTimeE") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore11MediaPlayer15clearMediaCacheERKN3WTF6StringENS1_8WallTimeE") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore16TrackPrivateBasedaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore16TrackPrivateBasedlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore16TrackPrivateBasenaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore16TrackPrivateBasenwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore17NowPlayingManagerdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore17NowPlayingManagerdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore17NowPlayingManagernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore17NowPlayingManagernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore17PageConsoleClientdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore17PageConsoleClientdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore17PageConsoleClientnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore17PageConsoleClientnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18CustomHeaderFieldsD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore18CustomHeaderFieldsD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18PlatformTimeRangesdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18PlatformTimeRangesdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18PlatformTimeRangesnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18PlatformTimeRangesnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18PrewarmInformationdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18PrewarmInformationdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18PrewarmInformationnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18PrewarmInformationnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18TextureMapperLayerdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18TextureMapperLayerdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18TextureMapperLayernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18TextureMapperLayernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore21MediaRecorderProviderD0Ev") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore21MediaRecorderProviderdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore21MediaRecorderProviderdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore21MediaRecorderProvidernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore21MediaRecorderProvidernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore22DefaultFilterOperationD0Ev") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore22EmptyFrameLoaderClientD0Ev") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore26ISOProtectionSchemeInfoBoxD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore26ISOProtectionSchemeInfoBoxD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore28InspectorFrontendClientLocal8SettingsD0Ev") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore28InspectorFrontendClientLocal8SettingsdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore28InspectorFrontendClientLocal8SettingsdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore28InspectorFrontendClientLocal8SettingsnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore28InspectorFrontendClientLocal8SettingsnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore30InspectorInstrumentationWebKit16interceptRequestERNS_14ResourceLoaderEON3WTF8FunctionIFvRKNS_15ResourceRequestEEEE") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore30InspectorInstrumentationWebKit24interceptRequestInternalERNS_14ResourceLoaderEON3WTF8FunctionIFvRKNS_15ResourceRequestEEEE") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore30InvertLightnessFilterOperationD0Ev") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore31BasicColorMatrixFilterOperationD0Ev") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore36ISOProtectionSystemSpecificHeaderBoxC1ERKS0_") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore36ISOProtectionSystemSpecificHeaderBoxC2ERKS0_") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore37BasicComponentTransferFilterOperationD0Ev") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore5Image12supportsTypeERKN3WTF6StringE") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore16MIMETypeRegistry24isSupportedImageMIMETypeERKN3WTF6StringE") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore6Path2DdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore6Path2DdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore6Path2DnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore6Path2DnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector14ConsoleMessagedaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector14ConsoleMessagedlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector14ConsoleMessagenaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector14ConsoleMessagenwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector14InspectorAgentdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector14InspectorAgentdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector14InspectorAgentnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector15RemoteInspectorD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector15RemoteInspectorD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector17BackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector17BackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector18InspectorHeapAgentdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector18InspectorHeapAgentdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector18InspectorHeapAgentnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector18InspectorHeapAgentnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector19InspectorAuditAgentdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector19InspectorAuditAgentdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector19InspectorAuditAgentnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector19InspectorAuditAgentnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector20CSSBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector20CSSBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector20DOMBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector20DOMBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector20InjectedScriptModuleD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector18InjectedScriptBaseD1Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector20InjectedScriptModuleD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector18InjectedScriptBaseD1Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector20InspectorTargetAgentdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector20InspectorTargetAgentdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector20InspectorTargetAgentnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector20InspectorTargetAgentnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21CSSFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21CSSFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21CSSFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21CSSFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21DOMFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21DOMFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21DOMFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21DOMFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21HeapBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21HeapBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21InjectedScriptManagerdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21InjectedScriptManagerdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21InjectedScriptManagernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21InjectedScriptManagernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21InspectorConsoleAgentdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21InspectorConsoleAgentdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21InspectorConsoleAgentnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21InspectorConsoleAgentnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21InspectorRuntimeAgentdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21InspectorRuntimeAgentdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21InspectorRuntimeAgentnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21InspectorRuntimeAgentnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21PageBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector21PageBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector22AuditBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector22AuditBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector22HeapFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector22HeapFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector22HeapFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector22HeapFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector22InspectorDebuggerAgentdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector22InspectorDebuggerAgentdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector22InspectorDebuggerAgentnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector22PageFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector22PageFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector22PageFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector22PageFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector22RemoteInspectionTargetD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector24RemoteControllableTargetD1Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector23CanvasBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector23CanvasBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector23TargetBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector23TargetBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector23WorkerBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector23WorkerBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24BrowserBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24BrowserBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24CanvasFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24CanvasFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24CanvasFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24CanvasFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24ConsoleBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24ConsoleBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24NetworkBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24NetworkBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24RuntimeBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24RuntimeBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24TargetFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24TargetFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24TargetFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24TargetFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24WorkerFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24WorkerFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24WorkerFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector24WorkerFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25BrowserFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25BrowserFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25BrowserFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25BrowserFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25ConsoleFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25ConsoleFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25ConsoleFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25ConsoleFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25DatabaseBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25DatabaseBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25DebuggerBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25DebuggerBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25NetworkFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25NetworkFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25NetworkFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25NetworkFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25RuntimeFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25RuntimeFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25RuntimeFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25RuntimeFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25TimelineBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector25TimelineBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26AnimationBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26AnimationBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26DatabaseFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26DatabaseFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26DatabaseFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26DatabaseFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26DebuggerFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26DebuggerFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26DebuggerFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26DebuggerFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26InspectorBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26InspectorBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26LayerTreeBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26LayerTreeBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26TimelineFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26TimelineFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26TimelineFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector26TimelineFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector27AnimationFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector27AnimationFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector27AnimationFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector27AnimationFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector27DOMStorageBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector27DOMStorageBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector27InspectorFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector27InspectorFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector27InspectorFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector27InspectorFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector27LayerTreeFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector27LayerTreeFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector27LayerTreeFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector27LayerTreeFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector28DOMDebuggerBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector28DOMDebuggerBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector28DOMStorageFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector28DOMStorageFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector28DOMStorageFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector28DOMStorageFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector28InspectorScriptProfilerAgentdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector28InspectorScriptProfilerAgentdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector28InspectorScriptProfilerAgentnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector28InspectorScriptProfilerAgentnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector31ScriptProfilerBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector31ScriptProfilerBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector32ScriptProfilerFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector32ScriptProfilerFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector32ScriptProfilerFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector32ScriptProfilerFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector33ApplicationCacheBackendDispatcherD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector33ApplicationCacheBackendDispatcherD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN9Inspector29SupplementalBackendDispatcherD2Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector34ApplicationCacheFrontendDispatcherdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector34ApplicationCacheFrontendDispatcherdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector34ApplicationCacheFrontendDispatchernaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN9Inspector34ApplicationCacheFrontendDispatchernwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZNK9Inspector15ScriptCallFrameeqERKS0_") "jmp " APS5_ASM_SYMBOL("_ZNK9Inspector15ScriptCallFrame7isEqualERKS0_") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore10JSDocument14finishCreationERN3JSC2VME") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore6JSNode14finishCreationERN3JSC2VME") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore11JSDOMWindowD1Ev") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore15JSDOMWindowBaseD1Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore11JSDOMWindowD2Ev") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore15JSDOMWindowBaseD1Ev") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore13JSHTMLElement14finishCreationERN3JSC2VME") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore9JSElement14finishCreationERN3JSC2VME") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore15JSSVGSVGElement14finishCreationERN3JSC2VME") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore9JSElement14finishCreationERN3JSC2VME") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore17FrameLoaderClientdaEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore17FrameLoaderClientdlEPv") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore17FrameLoaderClientnaEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore17FrameLoaderClientnwEm") "jmp " APS5_ASM_SYMBOL("_ZN3WTF10fastMallocEm") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore17JSHTMLLinkElement14finishCreationERN3JSC2VME") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore13JSHTMLElement14finishCreationERN3JSC2VME") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore17LibWebRTCProviderD0Ev") "jmp " APS5_ASM_SYMBOL("_ZN3WTF8fastFreeEPv") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18JSHTMLImageElement14finishCreationERN3JSC2VME") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore13JSHTMLElement14finishCreationERN3JSC2VME") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18JSHTMLInputElement14finishCreationERN3JSC2VME") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore13JSHTMLElement14finishCreationERN3JSC2VME") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18JSHTMLMediaElement14finishCreationERN3JSC2VME") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore13JSHTMLElement14finishCreationERN3JSC2VME") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore18JSHTMLVideoElement14finishCreationERN3JSC2VME") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore18JSHTMLMediaElement14finishCreationERN3JSC2VME") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore19JSHTMLSelectElement14finishCreationERN3JSC2VME") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore13JSHTMLElement14finishCreationERN3JSC2VME") "\n");
__asm__(APS5_ASM_FUNCTION("_ZN7WebCore9JSElement14finishCreationERN3JSC2VME") "jmp " APS5_ASM_SYMBOL("_ZN7WebCore6JSNode14finishCreationERN3JSC2VME") "\n");
#endif
