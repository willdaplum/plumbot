# Use an existing base image
FROM ubuntu:24.04

# SHELL ["/bin/bash", "-c"]

# Set the working directory in the container
WORKDIR /plumbot

# Copy application files from host to container
COPY . .

# Install "default" dependencies
RUN apt-get update && apt-get install -y \
    python3 \
    python3-pip \
    python3-venv \
    git \
    wget \
    tar

# Requires cmake 3.28.3?
RUN wget https://cmake.org/files/v3.28/cmake-3.28.3-linux-aarch64.tar.gz
RUN tar xz -f cmake-3.28.3-linux-aarch64.tar.gz -C /opt
ENV PATH="/opt/cmake-3.28.3-linux-aarch64/bin:$PATH"

# Install format dependencies in venv
# RUN python3 -m venv env
# RUN source env/bin/activate
RUN pip3 install clang-format==14.0.6 cmake_format==0.6.11 pyyaml --break-system-packages

# Configure
RUN cmake -S test -B build

# Debug
RUN cmake --version

# Set the default command to execute when the container starts
CMD python3 --version
# CMD cmake --build build --target check-format