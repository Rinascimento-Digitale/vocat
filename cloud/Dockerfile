FROM golang:1.24-alpine AS build
WORKDIR /src
COPY go.mod go.sum* ./
RUN go mod download
COPY . .
RUN CGO_ENABLED=0 go build -o /vocat-cloud ./cmd/vocat-cloud

FROM alpine:3.21
COPY --from=build /vocat-cloud /usr/local/bin/vocat-cloud
EXPOSE 8080
ENTRYPOINT ["/usr/local/bin/vocat-cloud"]
