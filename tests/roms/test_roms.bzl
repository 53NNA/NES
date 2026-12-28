"""Downloads public NES test programs for the integration tests.

They have no clear license, so we do not keep copies in this repo. Bazel downloads
them the first time they are needed. The checksums make sure that everyone gets
exactly the same files.
"""

_COMMIT = "95d8f621ae55cee0d09b91519a8989ae0e64753b"
_URL = "https://raw.githubusercontent.com/christopherpow/nes-test-roms/{}/{}"

# File name to SHA-256 checksum.
_FILES = {
    "other/nestest.nes": "f67d55fd6b3cf0bad1cc85f1df0d739c65b53e79cecb7fea8f77ec0eadab0004",
    "other/nestest.log": "442c4dd5539c7e88b3fd73c7b732a7eadbd22b47c2cd9e58397ef147f64f6f8f",
    "instr_test-v5/rom_singles/01-basics.nes": "4dd1cdd406bc3f747972e7da314ce8ca89321eb7a836c1ced569ee54ae44a384",
    "instr_test-v5/rom_singles/02-implied.nes": "1c4d4fa130cf6feebc072543a5cd3627ae71063b56b08642bf43e9a6c6f44996",
    "instr_test-v5/rom_singles/03-immediate.nes": "6f7ad8ff31c762c37deaee0f323df03eb94025cf1f3b0343ebe6fe567da0e943",
    "instr_test-v5/rom_singles/04-zero_page.nes": "7a8feada4bb4460250c8f05401e5d728878bbe71956756d0b11d488e57eb12fd",
    "instr_test-v5/rom_singles/05-zp_xy.nes": "767f422dc4e651e331456b207f7c6d60d19329fde0c0827e83591dbd91ae5e23",
    "instr_test-v5/rom_singles/06-absolute.nes": "98df36dc4fcc4f37d9eb0539c71283020776b1e5dc6a6ce58671739a8d6534af",
    "instr_test-v5/rom_singles/07-abs_xy.nes": "9ff58d77d8d384cc918fcd3ed877898c5e7330cd475ed2dafb11cbe80ff32eff",
    "instr_test-v5/rom_singles/08-ind_x.nes": "2ec6f5d4a8caee5d8295cebe563f203c26ea9bc05f1dbc967feb88f5dc4f261f",
    "instr_test-v5/rom_singles/09-ind_y.nes": "0fbc8b228d5daa83a4a083bf87ae3a61b5247ebdd91a6b91c8cf8c42784804ac",
    "instr_test-v5/rom_singles/10-branches.nes": "63ab768e88931db6f7dfcfafe43d5e29ebc3dcb80da8fc7fcda8c930f34aef54",
    "instr_test-v5/rom_singles/11-stack.nes": "c534191fe3ea4c8940944fda98dd58eb42710268d453f97e8e2c4ae7f15f9cdb",
    "instr_test-v5/rom_singles/12-jmp_jsr.nes": "f5b4652690fc04e6b573a2b3b54a29407ad0615d3c264e7cb618b6694b50de55",
    "instr_test-v5/rom_singles/13-rts.nes": "b711d25bc55585c252046a1304a0bc64c13cacce7c96a1bac5c8e91f9fc2597f",
    "instr_test-v5/rom_singles/14-rti.nes": "f084b00605be1840946b53935032581e68abe1bb24479942751cfe46ddfcb280",
    "instr_test-v5/rom_singles/15-brk.nes": "da7ae9a191c4483b540771e15b1f6f18df68f1d1ecd717b59ea8b1ee3596ec3e",
    "instr_test-v5/rom_singles/16-special.nes": "7d03410b61784e49920901e84b00a4f31a19078391f20005c6fac9036d2190f7",
    "instr_misc/rom_singles/01-abs_x_wrap.nes": "892e892b3b5d3526913b5491252f628d987baf44509dd28a7d109efc8a16bacc",
    "instr_misc/rom_singles/02-branch_wrap.nes": "2e535f572a16ab0e27bf6e076de6aaa2a9885c9ae1b02acda7853810529b24c5",
    "cpu_reset/ram_after_reset.nes": "f1802a5618aaaa0c4d592caa45b0b13c54082af93fc311bda0c27bceacbc7c7f",
    "cpu_reset/registers.nes": "a30f33fb6c9f56012fba38dc85ddc3dccc06bfc0b25fef7711b63f8207279715",
}

def _test_roms_impl(ctx):
    # Start all the downloads together, then wait for them.
    downloads = [
        ctx.download(
            url = _URL.format(_COMMIT, name),
            output = name,
            sha256 = checksum,
            block = False,
        )
        for name, checksum in _FILES.items()
    ]
    for download in downloads:
        download.wait()

    # The tests find the ROMs by looking next to this file.
    ctx.file("folder.txt", "The test ROMs are in this folder.\n")
    ctx.file("BUILD.bazel", """
exports_files(["folder.txt"])

filegroup(
    name = "test_roms",
    srcs = glob(["**/*.nes", "**/*.log"]),
    visibility = ["//visibility:public"],
)
""")

test_roms = repository_rule(implementation = _test_roms_impl)
