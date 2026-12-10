# Driver compatibility

Binary-level checks performed on 2026-12-10; hardware testing is limited to the M4800.

## Distinct miniVDD binaries

| Original SHA-256 | Patch offset | Memory field | Patched SHA-256 |
| --- | --- | --- | --- |
| `bbd2e6d209bc9f963a1417086a2c1824ab66bdf91f9bbfeed77ee4d1bbebde52` | `0x410aa` | `0xd4` | `6360f3d6d1789347d0fc21766921806e6e64752d0cc4ef5920acb7117a441404` |
| `62e82107f44f4a6c4dde888915a6bfda2b2c9c19c0439b38ca267ea81702921d` | `0x4125a` | `0xd4` | `4cd48599078df479000a840589c2272c2abd5d3d4846effa6829c31b0fde1e45` |
| `af2aa0f4e01706bbba7fd201ff55159d363b06e6b5ca794ab34973ed4bd9d8d2` | `0x4125a` | `0xd4` | `56c0d56bec15c9ed1c30fd0bc57a2552ddaec2f17f15910678b5f59d0359b58f` |
| `d7f85dbbd87df0bace80d296a3b3f822b4b50ea320248192fc2f1e75082584f0` | `0x4125a` | `0xd4` | `bfa6b388c6ee2a343611805bf6bdc09cd45a6d2d3d662d8b511cc5cd3bf2a3b0` |
| `7c115fcdb73631715c52915bbbdd841c6d576c7b779c06213f9dabc27edff63c` | `0x410aa` | `0xd4` | `92852f2c0dac45a9192615d0e7041de117aad7fcaf2fae480079d88572186306` |
| `7540f68d20da2d360b160d7413ebf38d7e621543328ca7a0430eaca8c2b12847` | `0x3b613` | `0xd0` | `d8b0f0f9cbf92feb5519200924fc0a088593872e1cbc1936c44c616ae9fe59d2` |
| `c241eeaba7ac00258a72806944ce3c8e2adea98aa3dd5a4cb3a9cac32c416169` | `0x41a8a` | `0xd4` | `7440c028554e45676e447059a24c6f9d32811ba028d1ed9a76422183f874c4ea` |
| `d4b3b4ec903d0886e28f67fca27b66cea50ce517980a001eb934fab61cf60377` | `0x4051a` | `0xd4` | `0ae418a97b2fd6a58a51bd36df16235916559202a55772f125f69b3e39fc80f9` |
| `72c7df4d27c9b15d96b397793218903060576b003102c97bbdd6780afd93adb4` | `0x3d2ef` | `0xd0` | `c64559e03a8effc4e62a25e4412dac3f52158c7e04d007f057e109740aab8477` |
| `7e45c869333e91070861ec0e51b728db73b1f50440ec54449c7188648342eb67` | `0x4107a` | `0xd4` | `7537588074efccb8323fed05dce0343821da76d5faf0fae9ef751ae973cd53b6` |
| `ec0a54ad6e0e52e69ba8cb44fa47df27f4e82e093c225bc5f86db7d3c121bf9e` | `0x410fa` | `0xd4` | `837d0e60835476446199d39af686446c253361ae29a91e3222350ac223f16014` |

## Packages and extracted modules

All modules below passed validation. Paths are relative to the corpus folder.

| Extracted module | Original SHA-256 prefix |
| --- | --- |
| `extracted\amigamerlin103\3dfxvs.vxd` | `bbd2e6d209bc` |
| `extracted\x3dfx-voodoo5-10800b\X3dfX-C-10800BETA\driver9x\3dfxvs.vxd` | `bbd2e6d209bc` |
| `extracted\vs-w9x-1.09.00-beta7\vs-w9x-1.09.00-beta7.exe_inno\app\driver9x\3DFXVS.VXD` | `bbd2e6d209bc` |
| `extracted\vs-w9x-1.09-beta9\vs-w9x-1.09-beta9.exe_inno\app\driver9x\3DFXVS.VXD` | `bbd2e6d209bc` |
| `extracted\vs-w9x-1.09-beta10\vs-w9x-1.09-beta10.exe_inno\app\driver9x\3DFXVS.VXD` | `bbd2e6d209bc` |
| `extracted\Voodoolizer_1.05.00\Voodoolizer_1.05.00_Win9x_Me\driver9x\3dfxvs.vxd` | `bbd2e6d209bc` |
| `extracted\voodoo45-10401b\Voodoo45-10401b\vs-w9x-1.04.01-beta.exe_contents\driver9x\3dfxvs.vxd` | `bbd2e6d209bc` |
| `extracted\voodoo45-10400\Voodoo45-10400.exe_contents\driver9x\3dfxvs.vxd` | `bbd2e6d209bc` |
| `extracted\omegadrive-voodoo345-win9x-103\w9x-me_v3-4-5_omega_drivers_103.exe_ace\driver9x\3dfxvs.vxd` | `bbd2e6d209bc` |
| `extracted\omegadrive-voodoo345-win9x-102\v3-4-5_w9x-me_102.exe_ace\3dfxvs.vxd` | `bbd2e6d209bc` |
| `extracted\NuDriver5\NuDriver7\driver9x\3dfxvs.vxd` | `bbd2e6d209bc` |
| `extracted\jofshvoodoo45\JofshVoodoo45\driver9x\3dfxvs.vxd` | `bbd2e6d209bc` |
| `extracted\amigamerlin-win9x-29\am29win9x\driver9x\3dfxvs.vxd` | `bbd2e6d209bc` |
| `extracted\amigamerlin-win9x-25b\amigamerlin25_9x.exe_contents\driver9x\3dfxvs.vxd` | `bbd2e6d209bc` |
| `extracted\x3dfx-voodoo5-10802b\x3dfx-c-10802\driver9x\3dfxvs.vxd` | `62e82107f44f` |
| `extracted\x3dfx-voodoo45-win9x-10804b\x3dfx_V5_Win9X_1.08.04.exe_contents\x3dfx_V5_Win9X_1.08.04\driver9x\3dfxvs.vxd` | `62e82107f44f` |
| `extracted\x3dfx-voodoo45-win9x-10803b\x3dfx_V5_Win9X_1.08.03\driver9x\3dfxvs.vxd` | `62e82107f44f` |
| `extracted\x3dfx-voodoo45-win9x-10700\x3dfx-Voodoo45-Win9x-10700.exe_contents\driver9x\3dfxvs.vxd` | `62e82107f44f` |
| `extracted\whitetigerx7-voodoo45-10702\whitetigerx7-voodoo45-10702b\3dfxvs.vxd` | `62e82107f44f` |
| `extracted\Raziel-Evolution_1.01.16_v45_w9x\Evolution for V4-5 (Lite)_1.01.16.exe_inno\app\3dfxvs.vxd` | `62e82107f44f` |
| `extracted\Raziel-Evolution_1.00.09_v45_w9x\Raziel64-Evolution-1.00.09_v45_w9x.exe_inno\app\3dfxvs.vxd` | `62e82107f44f` |
| `extracted\Raziel-Evolution-1.00.00-beta_v45_w9x\Raziel-Evolution-1.00.00-beta_v45_win9x.exe_inno\app\driver9x\3dfxvs.vxd` | `62e82107f44f` |
| `extracted\Raziel-Evolution-09-v45_w9x-full\Evolution for V4-5 (Full).exe_inno\app\driver9x\3dfxvs.vxd` | `62e82107f44f` |
| `extracted\mikepedo11\mikepedo11.exe_contents\mikepedo11\driver9x\3DFXVS.VXD` | `62e82107f44f` |
| `extracted\amigamerlin105\Amigamerlin105.exe_ace\driver9x\3dfxvs.vxd` | `62e82107f44f` |
| `extracted\amigamerlin-20-win9x\amigamerlin20.exe_contents\amigamerlin20\driver9x\3dfxvs.vxd` | `62e82107f44f` |
| `extracted\amigamerlin-106\amigamerlin106.exe_contents\amigamerlin106\driver9x\3dfxvs.vxd` | `62e82107f44f` |
| `extracted\3dfx.Wide.driver.v1.3\3dfx Wide driver v1.3\driver9x\3DFXVS.VXD` | `62e82107f44f` |
| `extracted\3dfx.Wide.driver.v1.2\3dfx Wide driver v1.2\driver9x\3DFXVS.VXD` | `62e82107f44f` |
| `extracted\3dfx.Wide.driver.v1.1\3dfx Wide driver v1.1\driver9x\3DFXVS.VXD` | `62e82107f44f` |
| `extracted\x3dfx-voodoo5-10800b\X3dfX-C-10800BETA\driver9x\3dfxv3.vxd` | `af2aa0f4e017` |
| `extracted\x3dfx-voodoo45-win9x-10700b\x3dfx-Voodoo45-Win9x-10700b.exe_contents\driver9x\3dfxvs.vxd` | `d7f85dbbd87d` |
| `extracted\voodoo5-6000-10200b\voodoo5-6000-10200b\driver9x\3dfxvs.vxd` | `7c115fcdb736` |
| `extracted\voodoo5-10001\v5-w9x-all-1.00.01.exe_contents\driver9x\3dfxvs.vxd` | `7540f68d20da` |
| `extracted\voodoo45-10300\vs-w9x-1.03.00.exe_contents\driver9x\3dfxvs.vxd` | `c241eeaba7ac` |
| `extracted\voodoo45-10103b\v5-w9x-1.01.03b.exe_contents\driver9x\3dfxvs.vxd` | `d4b3b4ec903d` |
| `extracted\voodoo45-10100\v5-w9x-all-1.01.00.exe_contents\driver9x\3dfxvs.vxd` | `72c7df4d27c9` |
| `extracted\via-voodoo5-w9x\VIA-Voodoo5\DRIVER9X\3dfxvs.vxd` | `7e45c869333e` |
| `extracted\3dfx.Wide.driver.v1.6\3dfx Wide driver v1.6\driver9x\3dfxvs.vxd` | `ec0a54ad6e0e` |
| `extracted\3dfx.Wide.driver.v1.5\3dfx Wide driver v1.5\driver9x\3dfxvs.vxd` | `ec0a54ad6e0e` |
| `extracted\3dfx.Wide.driver.v1.4\3dfx Wide driver v1.4\driver9x\3dfxvs.vxd` | `ec0a54ad6e0e` |

Amigamerlin 1.04 update contains only configuration files, so there is no miniVDD to patch.

NuDriver1, NuDriver2.0, NuDriver3 and NuDriver4 were not recovered: the consulted download links returned HTTP 404. See driver-corpus.json.

No claim of coverage for every historical debug/prototype build is made. Unknown code layouts are rejected.
