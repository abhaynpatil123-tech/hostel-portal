FROM gcc:13 AS build
WORKDIR /app
COPY main.cpp .
RUN g++ -O2 -std=c++17 -static main.cpp -o hostel
FROM debian:bookworm-slim
WORKDIR /app
COPY --from=build /app/hostel .
COPY public ./public
COPY data ./data
ENV PORT=8080
CMD ["./hostel"]
