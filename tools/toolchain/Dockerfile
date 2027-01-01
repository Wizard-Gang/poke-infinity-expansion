FROM node:26.7.0-bookworm-slim@sha256:2b028cd57303b2761d24173789c85a013558d6cf20e78f51723385f368b6e34d
# The game tests run the emulator in game/tools/mgba, an x86-64 program, so its two libraries are here for that system too.
# Every Debian package comes from one dated archive, so a rebuild gets the same versions. Move the date on purpose.
RUN sed -i -E 's|^URIs: http://deb.debian.org/(.*)$|URIs: http://snapshot.debian.org/archive/\1/20261226T000000Z|' \
      /etc/apt/sources.list.d/debian.sources \
    && ! grep -q '^URIs:.*deb\.debian\.org' /etc/apt/sources.list.d/debian.sources \
    && dpkg --add-architecture amd64 \
    && apt-get -o Acquire::Check-Valid-Until=false -o Acquire::Retries=5 update \
    && apt-get -o Acquire::Retries=5 install -y --no-install-recommends \
      build-essential ca-certificates chromium git libpng-dev pkg-config procps python3 xz-utils libc6:amd64 libelf1:amd64 \
    && rm -rf /var/lib/apt/lists/* && apt-get clean \
    && mkdir -p /opt/google/chrome && ln -s /usr/bin/chromium /opt/google/chrome/chrome

RUN --mount=type=bind,target=/inputs \
    cd /inputs && echo "c8824bffd057afce2259f7618254e840715f33523a3d4e4294f471208f976764  arm-gnu-toolchain-13.3.rel1-aarch64-arm-none-eabi.tar.xz" | sha256sum -c - \
    && mkdir /opt/arm && tar -xJf arm-gnu-toolchain-13.3.rel1-aarch64-arm-none-eabi.tar.xz -C /opt/arm --strip-components=1
ENV PATH="/opt/arm/bin:${PATH}"
COPY smoke.sh /usr/local/share/toolchain/smoke.sh
USER node
WORKDIR /tmp
CMD ["sh", "/usr/local/share/toolchain/smoke.sh"]
