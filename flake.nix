{
  description = "Hackintosh for the IdeaPad Slim 5 (Ryzen AI): development shell";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs =
    { nixpkgs, ... }:
    let
      systems = [
        "x86_64-linux"
        "aarch64-linux"
        "x86_64-darwin"
        "aarch64-darwin"
      ];
      forAllSystems = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
    in
    {
      devShells = forAllSystems (pkgs: {
        default = pkgs.mkShell {
          packages = with pkgs; [
            bun
            nodejs_latest
            git
            gnumake
            curl
            unzip
            python3
            acpica-tools
            gptfdisk
            dosfstools
            util-linux
            libuuid
            aria2
            dmg2img
            clang
            lld
            llvm
            cmake
            openssl
            pkg-config
          ];
        };
      });

      formatter = forAllSystems (pkgs: pkgs.nixfmt);
    };
}
