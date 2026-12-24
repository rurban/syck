<?php
/*
 * syck against the yaml extension from PECL, the libyaml binding of php.
 *
 *   php -d extension=ext/php/modules/syck.so -d extension=yaml.so \
 *       bench/bench.php [-t seconds] file.yaml ...
 *
 * Prints tab separated: file, bytes, op, impl, ms, MB/s. The best of 5.
 * "dump" writes the data which the same extension did load.
 */
/* no notice per unknown tag, as "!ruby/regexp" */
error_reporting(E_ALL & ~E_NOTICE);
$min_time = 0.3;
const REPEATS = 5;

$impls = [
    ['syck', 'syck_load', 'syck_dump'],
    ['libyaml', 'yaml_parse', 'yaml_emit'],
];

function bench(callable $fn, $arg, float $min_time): float
{
    $n = 1;
    while (true) {
        $t0 = hrtime(true);
        for ($i = 0; $i < $n; $i++) {
            $fn($arg);
        }
        $t = (hrtime(true) - $t0) / 1e9;
        if ($t >= $min_time / 4) {
            break;
        }
        $n *= 2;
    }
    $n = (int)($n * $min_time / $t) + 1;
    $best = INF;
    for ($r = 0; $r < REPEATS; $r++) {
        $t0 = hrtime(true);
        for ($i = 0; $i < $n; $i++) {
            $fn($arg);
        }
        $t = (hrtime(true) - $t0) / 1e9 / $n;
        $best = min($best, $t);
    }
    return $best;
}

$args = array_slice($argv, 1);
if (($args[0] ?? '') === '-t') {
    $min_time = (float)$args[1];
    $args = array_slice($args, 2);
}
foreach ($args as $path) {
    $name = basename($path);
    $text = file_get_contents($path);
    $size = strlen($text);
    $data = [];
    foreach ($impls as [$impl, $load, $dump]) {
        try {
            $d = @$load($text);
            if ($d === false || $d === null) {
                throw new Exception(error_get_last()['message'] ?? 'no data');
            }
            $data[$impl] = $d;
        } catch (Throwable $e) {
            printf("%s\t%d\tload\t%s\tERROR %s\n", $name, $size, $impl, substr(strtok($e->getMessage(), "\n"), 0, 60));
        }
    }
    $same = count($data) == 2 && $data['syck'] == $data['libyaml'];
    printf("%s\t%d\tverify\t%s\n", $name, $size, $same ? 'same data' : 'data differs');
    foreach ($impls as [$impl, $load, $dump]) {
        if (!array_key_exists($impl, $data)) {
            continue;
        }
        $t = bench($load, $text, $min_time);
        printf("%s\t%d\tload\t%s\t%.4f\t%.1f\n", $name, $size, $impl, $t * 1e3, $size / $t / 1e6);
        try {
            $dump($data[$impl]);
        } catch (Throwable $e) {
            printf("%s\t%d\tdump\t%s\tERROR %s\n", $name, $size, $impl, substr(strtok($e->getMessage(), "\n"), 0, 60));
            continue;
        }
        $t = bench($dump, $data[$impl], $min_time);
        printf("%s\t%d\tdump\t%s\t%.4f\t%.1f\n", $name, $size, $impl, $t * 1e3, $size / $t / 1e6);
    }
}
