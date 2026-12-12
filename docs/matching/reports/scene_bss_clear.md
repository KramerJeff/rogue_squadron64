# main/scene_bss_clear

## Data and bss in C (2026-12-12)

Owns `asm/data/main/9E9D0.data.s` 0x0-0xC0 (0xC0 bytes): the four controller settings (`WedgesControllerSettings`, `JansonsControllerSettings`, `LukesControllerSettings`, `HobbiesControllerSettings`, `union ControllerSettings`, header `main/data_9E9D0.h`) and `D_main_8009DE60` as `u32[12]` (8.0f at +0x10, then the garbage pad words `8FC50004 00851821 00431021` that end the previous file). No main code uses them. OBJECT MATCH.
