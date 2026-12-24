#!/usr/bin/perl
# YAML::Syck against YAML::XS, the libyaml binding of perl.
#
#   perl -Mblib=ext/perl bench/bench.pl [-t seconds] file.yaml ...
#
# Prints tab separated: file, bytes, op, impl, ms, MB/s. The best of 5.
# "dump" writes the data which the same module did load.
# YAML::XS resolves booleans and decodes UTF-8, so YAML::Syck does it too.
use strict;
use warnings;
use File::Basename qw(basename);
use Time::HiRes qw(clock_gettime CLOCK_MONOTONIC);
use YAML::Syck ();
use YAML::XS   ();

$YAML::Syck::ImplicitTyping  = 1;
$YAML::Syck::ImplicitUnicode = 1;

my $min_time = 0.3;
my $repeats  = 5;

my @impls = (
    [ 'syck',    \&YAML::Syck::Load, \&YAML::Syck::Dump ],
    [ 'libyaml', \&YAML::XS::Load,   \&YAML::XS::Dump ],
);

sub now { clock_gettime(CLOCK_MONOTONIC) }

sub bench {
    my ( $fn, $arg ) = @_;
    my ( $n, $t ) = ( 1, 0 );
    while (1) {
        my $t0 = now();
        $fn->($arg) for 1 .. $n;
        $t = now() - $t0;
        last if $t >= $min_time / 4;
        $n *= 2;
    }
    $n = int( $n * $min_time / $t ) + 1;
    my $best;
    for ( 1 .. $repeats ) {
        my $t0 = now();
        $fn->($arg) for 1 .. $n;
        $t    = ( now() - $t0 ) / $n;
        $best = $t if !defined $best || $t < $best;
    }
    return $best;
}

# the same structure, with the scalars compared as strings
sub same {
    my ( $x, $y ) = @_;
    return 0 if ref $x ne ref $y;
    if ( ref $x eq 'HASH' ) {
        return 0 if keys %$x != keys %$y;
        for ( keys %$x ) {
            return 0 if !exists $y->{$_} || !same( $x->{$_}, $y->{$_} );
        }
        return 1;
    }
    if ( ref $x eq 'ARRAY' ) {
        return 0 if @$x != @$y;
        for ( 0 .. $#$x ) {
            return 0 if !same( $x->[$_], $y->[$_] );
        }
        return 1;
    }
    return 0 if defined $x != defined $y;
    return !defined $x || "$x" eq "$y";
}

if ( @ARGV && $ARGV[0] eq '-t' ) {
    shift;
    $min_time = shift;
}
$| = 1;
for my $path (@ARGV) {
    my $name = basename($path);
    open my $fh, '<:raw', $path or die "$path: $!";
    my $text = do { local $/; <$fh> };
    close $fh;
    my $size = length $text;
    my %data;
    for (@impls) {
        my ( $impl, $load ) = @$_;
        my $d = eval { $load->($text) };
        if ( !defined $d ) {
            my $err = ( split /\n/, $@ || 'no data' )[0];
            printf "%s\t%d\tload\t%s\tERROR %s\n", $name, $size, $impl, substr( $err, 0, 60 );
            next;
        }
        $data{$impl} = $d;
    }
    my $same = keys %data == 2 && same( $data{syck}, $data{libyaml} );
    printf "%s\t%d\tverify\t%s\n", $name, $size, $same ? 'same data' : 'data differs';
    for (@impls) {
        my ( $impl, $load, $dump ) = @$_;
        next if !exists $data{$impl};
        my $t = bench( $load, $text );
        printf "%s\t%d\tload\t%s\t%.4f\t%.1f\n", $name, $size, $impl, $t * 1e3, $size / $t / 1e6;
        if ( !defined eval { $dump->( $data{$impl} ) } ) {
            printf "%s\t%d\tdump\t%s\tERROR %s\n", $name, $size, $impl, substr( ( split /\n/, $@ )[0], 0, 60 );
            next;
        }
        $t = bench( $dump, $data{$impl} );
        printf "%s\t%d\tdump\t%s\t%.4f\t%.1f\n", $name, $size, $impl, $t * 1e3, $size / $t / 1e6;
    }
}
