{
  description = "Microsoft Cangjie input method engine for Fcitx5";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs =
    {
      self,
      nixpkgs,
      flake-utils,
    }:
    flake-utils.lib.eachDefaultSystem (
      system:
      let
        pkgs = nixpkgs.legacyPackages.${system};

        fcitx5-microsoft-cangjie = pkgs.stdenv.mkDerivation {
          pname = "fcitx5-microsoft-cangjie";
          version = "1.0.0";

          src = pkgs.lib.cleanSourceWith {
            src = ./.;
            filter =
              path: type:
              let
                baseName = baseNameOf path;
              in
              !(type == "directory" && (baseName == "build" || baseName == "result" || baseName == ".git"));
          };

          nativeBuildInputs = with pkgs; [
            cmake
            kdePackages.extra-cmake-modules
            pkg-config
          ];

          buildInputs = with pkgs; [
            fcitx5
            libcanberra
          ];

          cmakeFlags = [
            "-DCMAKE_BUILD_TYPE=Release"
            "-DCMAKE_INSTALL_LIBDIR=lib"
            "-DCMAKE_INSTALL_DATADIR=share"
          ];

          meta = {
            description = "Microsoft Cangjie input method engine for Fcitx5";
            platforms = pkgs.lib.platforms.linux;
          };
        };
      in
      {
        packages = {
          default = fcitx5-microsoft-cangjie;
          inherit fcitx5-microsoft-cangjie;
        };

        devShells.default = pkgs.mkShell {
          inputsFrom = [ fcitx5-microsoft-cangjie ];
          packages = with pkgs; [ clang-tools ];
        };
      }
    );
}
