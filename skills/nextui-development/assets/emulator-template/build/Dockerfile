# As the tool template's: Debian bullseye from x86_64 to arm64, glibc 2.31
FROM --platform=linux/amd64 debian:bullseye
RUN printf '%s\n' "deb http://archive.debian.org/debian bullseye main" \
      "deb http://archive.debian.org/debian bullseye-updates main" \
      "deb http://archive.debian.org/debian-security bullseye-security main" > /etc/apt/sources.list \
 && apt-get -o Acquire::Check-Valid-Until=false update \
 && apt-get install -y --no-install-recommends gcc-aarch64-linux-gnu g++-aarch64-linux-gnu make git ca-certificates file zip unzip
