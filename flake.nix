{
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = { self, nixpkgs }:
    let
      pkgs = nixpkgs.legacyPackages.x86_64-linux;
    in {
       devShells.x86_64-linux.default = pkgs.mkShell {
        packages = with pkgs; [
          gcc
          gnumake
          gdb
          binutils
          clang-tools # for clangd 

          # replaces C:\gcc-arm-none-eabi-10.3-2021.10 and comes with all needed libraires
          gcc-arm-embedded
        ];
      };
    };
}
