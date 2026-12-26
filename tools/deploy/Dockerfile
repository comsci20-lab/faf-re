# Build from tools/:  docker build -f deploy/Dockerfile -t <registry>/mpemu-server:<tag> .
FROM golang:1.27.5-alpine@sha256:8a75a689dd0c842764e6df05ff6d8a06fd2c2824f3668352f747bef28e6b39fa AS build
WORKDIR /src
COPY go.mod go.sum ./
RUN go mod download
COPY . .
RUN CGO_ENABLED=0 go build -trimpath -ldflags '-s -w' -o /out/mpemu-server ./cmd/mpemu-server

FROM gcr.io/distroless/static-debian13:nonroot@sha256:8ce6dd87e9823c5b48dcfb2c8604714ccb351ce59607327bcc4957448da279b5
COPY --from=build /out/mpemu-server /mpemu-server
# MPEMU_SECRET comes from the orchestrator (Vault / secrets-store CSI), never the image.
ENTRYPOINT ["/mpemu-server", "-http", "0.0.0.0:8080", "-logs", "/tmp/mpemu-logs"]
