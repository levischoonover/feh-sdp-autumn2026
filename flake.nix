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
          pkg-config # for compile dependency
        ];

        # Libraries/headers for the simulator's tigr window layer (X11 + OpenGL)
        buildInputs = with pkgs; [
          libx11
          libGL
          libGLU
        ];
      };
    };
}
