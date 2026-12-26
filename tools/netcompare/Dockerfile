# The network lab's image (tools/netcompare/lab.py): the Linux build image (tools/linux/Dockerfile, tagged
# scfa-linux:22.04), so the binaries built there run here, plus what the lab needs to make networks: iproute2 (ip, tc
# with netem and tbf), iptables and conntrack for the home routers' address translation, coturn for STUN and TURN, and
# iperf3 for a second device's traffic on a player's line. Run it with --privileged.
#
# The adapter designs (--design adapter, adapter-shipped) run FAF's Java ICE adapter, whose 3.3.x jars are built for
# a Java that Ubuntu 22.04 has no package of, so the image takes that of Eclipse Temurin (IMAGE netlab-java).
# The adapter measures its TURN servers with the system `ping` (iputils-ping).
#
#   docker build -t scfa-netlab:22.04 tools/netcompare
FROM eclipse-temurin:25-jre-jammy@sha256:61902da0fe68cdaaf5f17c467b2caefad3fe5c82c8de7bc5a994b6d3cb32c9d0 AS java
FROM scfa-linux:22.04
USER root
RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      iproute2 iptables conntrack coturn iperf3 iputils-ping curl ca-certificates \
 && rm -rf /var/lib/apt/lists/*
COPY --from=java /opt/java/openjdk /opt/java
RUN /opt/java/bin/java -version
# The FAF client starts the adapter with its own JavaFX jars on the class path (IceAdapterImpl.buildCommand); the
# adapter's log appender needs them even with no window. These are LIBRARY netlab-javafx.
ADD --chmod=644 --checksum=sha256:32425946bb8b8db0717cfa2fb2e00e21cd489f35b9662b6faca18b615a4a9669 \
  https://repo1.maven.org/maven2/org/openjfx/javafx-base/25/javafx-base-25-linux.jar /opt/javafx/
ADD --chmod=644 --checksum=sha256:3e518bc17ee558559a2ac58a5f7fd452615108d9d5088f65b13bee9399c3722b \
  https://repo1.maven.org/maven2/org/openjfx/javafx-graphics/25/javafx-graphics-25-linux.jar /opt/javafx/
ADD --chmod=644 --checksum=sha256:37355e4d91c67e88fd9815f601e6ac5b55ddde9f5e9b93fc8f4aa04577e691d3 \
  https://repo1.maven.org/maven2/org/openjfx/javafx-controls/25/javafx-controls-25-linux.jar /opt/javafx/
ADD --chmod=644 --checksum=sha256:394ae32f64c122c14fbd10ef49bdde7dbb05569b7ab8e7f9f170c81924b95a2b \
  https://repo1.maven.org/maven2/org/openjfx/javafx-fxml/25/javafx-fxml-25-linux.jar /opt/javafx/
ENV PATH=/opt/java/bin:$PATH
