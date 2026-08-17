{
    inputs = {
        nixpkgs.url = "https://flakehub.com/f/NixOS/nixpkgs/0.1";
        flake-utils.url = "github:numtide/flake-utils";
    };

    outputs = { self, nixpkgs, flake-utils }@inputs:
    let
        inherit (nixpkgs) lib;
        overlay = final: prev: {
            openrgb = prev.openrgb.overrideAttrs (old: {
                src = lib.cleanSourceWith {
                    src = ./.;
                    filter = path: type:
                    type == "directory" || !lib.hasSuffix ".o" path;
                };
                version = "git";
            });
        };
        openrgbSystems = lib.platforms.linux;
    in
    flake-utils.lib.eachSystem openrgbSystems (
        system:
            let
                pkgs = import nixpkgs {
                    inherit system;
                    overlays = [
                        inputs.self.overlays.default
                    ];
                };
            in
            {
                devShells.default = pkgs.mkShell {
                    inputsFrom = [ pkgs.openrgb ];
                    shellHook = ''
                        # multithreaded builds
                        export MAKEFLAGS="-j$(nproc)"

                        # make qmake find lrelease correctly
                        export QMAKEFLAGS="QT_TOOL.lrelease.binary=$(command -v lrelease)"
                    '';
                };
                packages.default = pkgs.openrgb;
                formatter = pkgs.nixfmt;
            }
    )
    // {
        overlays.default = overlay;
    };
}
