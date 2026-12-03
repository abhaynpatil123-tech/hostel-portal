FROM gcc:13 AS build
WORKDIR /app
COPY main.cpp .
RUN g++ -O2 -std=c++17 main.cpp -o hostel
FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y libstdc++6 && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY --from=build /app/hostel .
COPY public ./public
COPY data ./data
ENV PORT=8080
CMD ["./hostel"]
