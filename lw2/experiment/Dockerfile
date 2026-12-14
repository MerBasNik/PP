FROM ubuntu:24.04

RUN apt-get update \
	&& apt-get install -y --no-install-recommends g++ python3 python3-matplotlib fonts-dejavu-core \
	&& rm -rf /var/lib/apt/lists/*

WORKDIR /work
