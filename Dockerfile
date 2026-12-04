FROM gcc:13
RUN apt-get update && apt-get install -y libcurl4-openssl-dev && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY main.cpp .
RUN g++ -O2 -std=c++17 main.cpp -o hostel -lcurl
COPY public ./public
COPY data ./data
ENV PORT=8080
CMD ["./hostel"]
