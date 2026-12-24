#!/usr/bin/env ruby
# syck against psych, the libyaml binding of ruby.
#
#   ruby -Iext/ruby/lib -Iext/ruby/ext/syck bench/bench.rb [-t seconds] file.yaml ...
#
# Prints tab separated: file, bytes, op, impl, ms, MB/s. The best of 5.
# "dump" writes the data which the same library did load.
require 'psych'
require 'syck'

$min_time = 0.3
REPEATS = 5

IMPLS = [
  ['syck', ->(s) { Syck.load(s) }, ->(d) { Syck.dump(d) }],
  ['libyaml', ->(s) { Psych.unsafe_load(s) }, ->(d) { Psych.dump(d) }]
].freeze

def now
  Process.clock_gettime(Process::CLOCK_MONOTONIC)
end

def bench(fn, arg)
  n = 1
  t = 0
  loop do
    t0 = now
    n.times { fn.call(arg) }
    t = now - t0
    break if t >= $min_time / 4
    n *= 2
  end
  n = (n * $min_time / t).to_i + 1
  best = nil
  REPEATS.times do
    t0 = now
    n.times { fn.call(arg) }
    t = (now - t0) / n
    best = t if best.nil? || t < best
  end
  best
end

args = ARGV.dup
if args[0] == '-t'
  $min_time = args[1].to_f
  args.shift(2)
end
args.each do |path|
  name = File.basename(path)
  text = File.read(path, encoding: 'UTF-8')
  size = text.bytesize
  data = {}
  IMPLS.each do |impl, load, _|
    begin
      data[impl] = load.call(text)
    rescue StandardError, SyntaxError => e
      puts "#{name}\t#{size}\tload\t#{impl}\tERROR #{e.message.lines.first.to_s.strip[0, 60]}"
    end
  end
  same = data.size == 2 && data['syck'] == data['libyaml']
  puts "#{name}\t#{size}\tverify\t#{same ? 'same data' : 'data differs'}"
  IMPLS.each do |impl, load, dump|
    next unless data.key?(impl)
    t = bench(load, text)
    puts format("%s\t%d\tload\t%s\t%.4f\t%.1f", name, size, impl, t * 1e3, size / t / 1e6)
    begin
      dump.call(data[impl])
    rescue StandardError => e
      puts "#{name}\t#{size}\tdump\t#{impl}\tERROR #{e.message.lines.first.to_s.strip[0, 60]}"
      next
    end
    t = bench(dump, data[impl])
    puts format("%s\t%d\tdump\t%s\t%.4f\t%.1f", name, size, impl, t * 1e3, size / t / 1e6)
    $stdout.flush
  end
end
