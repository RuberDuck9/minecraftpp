{

  description = "Minecraft++";

  inputs = {
    nixpkgs.url = "github:Nixos/nixpkgs/nixos-26.05";
  };

  outputs = { self, nixpkgs }: 
    let 
      supportedSystems = [ "x86_64-linux" "aarch64-linux" ];
      forAllSystems = nixpkgs.lib.genAttrs supportedSystems;
    in
    {
      packages = forAllSystems (system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
        in
        {
          default = pkgs.stdenv.mkDerivation {
            pname = "minecraftpp";
            version = "0.0.1";
            src = ./.;

            nativeBuildInputs = with pkgs; [
              cmake
              ninja
              pkg-config
              wayland-scanner
            ];

           buildInputs = with pkgs; [
              wayland
              wayland-protocols
              libxkbcommon
              libX11
              libXinerama
              libXcursor
              libXi
              libXext
              libXrandr
              libGL
            ];
        };
      });

    devShells = forAllSystems (system:
      let
        pkgs = nixpkgs.legacyPackages.${system};
      in
      {
        default = pkgs.mkShell {
          inputsFrom = [ self.packages.${system}.default ];

          nativeBuildInputs = with pkgs; [
              gdb
          ];

          buildInputs = with pkgs; [
              libGL
          ];

          LD_LIBRARY_PATH = "/run/opengl-driver/lib:" + pkgs.lib.makeLibraryPath (with pkgs; [
            libGL 
            wayland
            libxkbcommon libX11 libXcursor libXi libXrandr libXinerama libXext
          ]);
        };
      });
    };

}
