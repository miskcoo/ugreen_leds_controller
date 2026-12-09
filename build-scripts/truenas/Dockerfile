ARG DEBIAN_RELEASE=bookworm
FROM debian:${DEBIAN_RELEASE}

RUN set -ex \
    && sed -i -- 's/Types: deb/Types: deb deb-src/g' /etc/apt/sources.list.d/debian.sources \
    && apt-get update \
    && apt-get install -y --no-install-recommends \
               build-essential \
               cdbs \
               devscripts \
               equivs \
               fakeroot \
               wget \
               git \
               gnupg \
               libarchive-tools \
               squashfs-tools \
    && apt-get clean \
    && rm -rf /tmp/* /var/tmp/*


