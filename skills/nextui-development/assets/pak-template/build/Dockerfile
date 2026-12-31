# Debian bullseye cross-compiling from x86_64 to arm64: glibc 2.31, older than both tg5040's and h700's.
# Bullseye's packages are in Debian's archive now, so its signatures' dates have passed.
FROM --platform=linux/amd64 debian:bullseye
RUN dpkg --add-architecture arm64 \
 && printf '%s\n' "deb http://archive.debian.org/debian bullseye main" \
      "deb http://archive.debian.org/debian bullseye-updates main" \
      "deb http://archive.debian.org/debian-security bullseye-security main" > /etc/apt/sources.list \
 && apt-get -o Acquire::Check-Valid-Until=false update \
 && apt-get install -y --no-install-recommends gcc-aarch64-linux-gnu g++-aarch64-linux-gnu make pkg-config file zip unzip qemu-user fonts-dejavu-core \
      libsdl2-dev:arm64 libsdl2-ttf-dev:arm64 libfreetype-dev:arm64 libpng-dev:arm64 libbrotli-dev:arm64 zlib1g-dev:arm64
ENV PKG_CONFIG_LIBDIR=/usr/lib/aarch64-linux-gnu/pkgconfig:/usr/share/pkgconfig
