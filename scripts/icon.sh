#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
# Copy the largest embedded PNG without re-encoding it.
perl -e '
  use strict;
  use warnings;
  my $ico = do { local $/; <> };
  my ($reserved,$type,$count) = unpack("vvv",$ico);
  die "Invalid ICO" unless !$reserved && $type == 1 && $count;
  my ($png,$max) = ("",0);
  for my $i (0..$count-1) {
    my ($w,$h,$size,$offset) = unpack("CCx6VV",substr($ico,6+16*$i,16));
    my $area = ($w||256)*($h||256);
    my $data = substr($ico,$offset,$size);
    next unless $area > $max && $data =~ /^\x89PNG\r\n\x1a\n/ && length($data)==$size;
    ($png,$max) = ($data,$area);
  }
  die "No embedded PNG" unless $max;
  open my $out, ">:raw", "visualization.spectrumaudio/resources/icon.png" or die $!;
  print $out $png;
' artwork/Spectrum.ico
