import os

from conan import ConanFile
from conan.tools import files


class VitasdkToolchainConan(ConanFile):
    name = "vitasdk-toolchain"
    lib_version = "2026.08"
    package_version = ".0"
    exports_sources = "cmake-toolchain.patch"
    version = "%s%s" % (lib_version, package_version)
    settings = "os", "arch"
    user = "blastrock"
    channel = "pkgj"

    # VitaSDK 2026.08 (release tag sdk-core-2026.08.0) is a versioned autobuild.
    # The SHA-256 is the one published in that release's SHA256SUMS file.
    VITASDK_SHA256 = (
        "10ca571c4d71265f9b8511db3d78bca5a7cf4f3d17929e20f58b4f340f2e1000"
    )
    # vitasdk/packages only publishes a single "master" release tag, so the
    # archive URLs are fixed but their contents can be replaced in place.
    # Pin every archive by the SHA-256 from the GitHub release asset digest
    # (all updated 2026-08-13 together with the 2026.08 autobuild).
    PACKAGES_SHA256 = {
        "libvita2d": "f2688386ca15e030450223812c65beea4d1ce930a79b8a99d04f99b55ab1a455",
        "libpng": "e502fac413e17b75a06f8f2a88f87daec13d83a33e9206713a0612ee245b72b8",
        "libjpeg-turbo": "87511c384b36f944655e298140f24215f3da8b59821deddca0f6a9c5e3438b78",
        "taihen": "afced213d9d308a665ef91809fd728614a92ec31b2fcf61cf1f6a3e98bec4014",
        "openssl": "d35a47aca776e568a630cfbf9d69e959e95c732cfcf964b73fefac8cb24175b1",
        "zstd": "b459390f8f6b6f5c7657d32d2681c82206b636133c4d277916e43270e0eec00b",
        "curl": "736d57b43be30d0125eb7751afcd063fe278fae472efa0ee28c9e1ca54dea603",
    }

    def source(self):
        files.download(
            self,
            "https://github.com/vitasdk/autobuilds/releases/download/sdk-core-2026.08.0/vitasdk-bootstrap-x86_64-linux-gnu.tar.bz2",
            filename="vitasdk.tar.bz2",
            sha256=self.VITASDK_SHA256,
        )
        files.unzip(self, "vitasdk.tar.bz2")

        for lib, sha256 in self.PACKAGES_SHA256.items():
            archive = "{}.tar.xz".format(lib)
            files.download(
                self,
                "https://github.com/vitasdk/packages/releases/download/master/{}".format(archive),
                filename=archive,
                sha256=sha256,
            )
            files.unzip(self, archive, os.path.join("vitasdk", "arm-vita-eabi"))

    def package(self):
        files.copy(self, pattern="*", src="vitasdk", dst=self.package_folder)

    def package_info(self):
        self.buildenv_info.define_path("VITASDK", os.path.join(self.package_folder))
        self.buildenv_info.append_path("PATH", os.path.join(self.package_folder, "bin"))
        self.buildenv_info.define_path(
            "CONAN_CMAKE_TOOLCHAIN_FILE",
            os.path.join(self.package_folder, "share", "vita.toolchain.cmake"),
        )

        self.conf_info.define(
            "tools.cmake.cmaketoolchain:user_toolchain",
            [os.path.join(self.package_folder, "share/vita.toolchain.cmake")],
        )
