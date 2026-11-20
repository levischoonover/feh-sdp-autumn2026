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
        ];

        # Libraries/headers for the simulator's tigr window layer (X11 + OpenGL)
        buildInputs = with pkgs; [
          binutils
          clang-tools # for clangd
          pkg-config # package paths
          libx11 # x11 support
          libGL # opengl support
          pipewire # audio
        ];
      };
    };
}
