# libSceAgcDriver

## change [FS table calls on macOS]

- [FS table calls on macOS](../../../core/libs/prx/libSceAgcDriver/Execution/include/Driver/DriverMemory.hpp) (libSceAgcDriver) - the driver's PS5 guest range starts at 0xfe0000000; its prior Apple host base, 0xee0000000, fell inside the guest arena's intentionally reserved 0x7ffffc000-0x1000000000 interval and could not be claimed. The driver now allocates an aligned 2 MiB guest range and rebases its FS table, shader literal pointers, user-data table pointers and table-entry targets to that runtime base. The relocation helper checks user-data pointer bounds, relocated values, unchanged neighbors and unchanged source storage; `ComputeFsTableCalls` exercises literal-pointer dispatch and runtime translation of the table pointer value. A full user-data shader dispatch has not yet been exercised by an iPhone title. Closes when: a LiveContainer title dispatch through a user-data-sourced table pointer is verified on device
