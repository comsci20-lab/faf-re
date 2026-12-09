# The network lab's image (tools/netcompare/lab.py): the Linux build image (tools/linux/Dockerfile, tagged
# scfa-linux:22.04), so the binaries built there run here, plus what the lab needs to make networks: iproute2 (ip, tc
# with netem and tbf), iptables and conntrack for the home routers' address translation, coturn for STUN and TURN, and
# iperf3 for a second device's traffic on a player's line. Run it with --privileged.
#
# The adapter designs (--design adapter, adapter-shipped) run FAF's Java ICE adapter, whose 3.3.x jars are built for
# Java 25 (class file version 69): Ubuntu 22.04 has no such package, so the image takes Eclipse Temurin's JRE 25. The
# adapter measures its TURN servers with the system `ping` (iputils-ping).
#
#   docker build -t scfa-netlab:22.04 tools/netcompare
FROM scfa-linux:22.04
USER root
RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      iproute2 iptables conntrack coturn iperf3 iputils-ping curl ca-certificates \
 && rm -rf /var/lib/apt/lists/*
RUN mkdir -p /opt/jre25 \
 && curl -fsSL 'https://api.adoptium.net/v3/binary/latest/25/ga/linux/x64/jre/hotspot/normal/eclipse' \
      | tar -xzf - -C /opt/jre25 --strip-components=1 \
 && /opt/jre25/bin/java -version
# The FAF client starts the adapter with its own JavaFX jars on the class path (IceAdapterImpl.buildCommand); the
# adapter's log appender needs them even with no window. The client's JavaFX is 25 (its build.gradle).
RUN mkdir -p /opt/javafx \
 && for m in base graphics controls fxml; do \
      curl -fsSL -o /opt/javafx/javafx-$m-25-linux.jar \
        https://repo1.maven.org/maven2/org/openjfx/javafx-$m/25/javafx-$m-25-linux.jar || exit 1; \
    done
ENV PATH=/opt/jre25/bin:$PATH
