# Faza 1: Build okruženje
FROM ubuntu:22.04 AS build

RUN apt-get update && apt-get install -y \
    build-essential \
    git \
    curl \
    zip \
    unzip \
    tar \
    pkg-config \
    make \
    autoconf \
    autoconf-archive \
    automake \
    libtool \
    libtool-bin \
    && rm -rf /var/lib/apt/lists/*

# Instaliraj vcpkg
RUN git clone https://github.com/microsoft/vcpkg.git /vcpkg \
    && /vcpkg/bootstrap-vcpkg.sh

# Instaliraj biblioteke preko vcpkg-a
RUN /vcpkg/vcpkg install cpp-httplib nlohmann-json libsodium openssl

# Kopiraj SAMO fajlove koji su nam potrebni za server
WORKDIR /app
COPY FAKULTET_Server/Server.cpp FAKULTET/Baza.cpp FAKULTET/Baza.h FAKULTET/sqlite3.c FAKULTET/sqlite3.h FAKULTET/StmtPtr.h ./

# Kompajliraj sqlite3.c posebno (C kompajler)
RUN gcc -c sqlite3.c -o sqlite3.o -I/vcpkg/installed/x64-linux/include

RUN g++ -std=c++17 -o fakultetServer \
    Server.cpp Baza.cpp sqlite3.o \
    -I/vcpkg/installed/x64-linux/include \
    -L/vcpkg/installed/x64-linux/lib \
    -lsodium -lssl -lcrypto -lpthread -ldl \
    -DCPPHTTPLIB_OPENSSL_SUPPORT

# Faza 2: finalna, lagana slika
FROM ubuntu:22.04
WORKDIR /app
COPY --from=build /app/fakultetServer ./

EXPOSE 8080
CMD ["./fakultetServer"]