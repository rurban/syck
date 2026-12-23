--TEST--
Check the types with load, and that dump round-trips
--SKIPIF--
<?php if (!extension_loaded("syck")) print "skip"; ?>
--INI--
date.timezone=UTC
--FILE--
<?php
class MySerializable implements Serializable {
  private $s; function __construct($s=null){$this->s=$s;}
  function serialize(){return $this->s;} function unserialize($x){$this->s=$x;}
  function __serialize(): array {return [$this->s];} function __unserialize(array $a): void {$this->s=$a[0];}
  function test(){return $this->s;} }
class SomeClass {}
$ok=0;$bad=0;
function t($n,$c){global $ok,$bad; if($c){$ok++;}else{$bad++;echo "FAIL $n\n";}}
foreach(["---\n","","~","null","Null","NULL"] as $s) t("null $s", syck_load($s)===null);
foreach(["yes","Yes","YES","true","True","TRUE","on","On","ON","!bool y","!bool Y"] as $s) t("true $s", syck_load($s)===true);
foreach(["no","No","NO","false","False","FALSE","off","Off","OFF","!bool n","!bool N"] as $s) t("false $s", syck_load($s)===false);
t("str", syck_load('a string')==='a string'); t("!str", syck_load('!str 12')==='12'); t("dq", syck_load('"12"')==='12'); t("sq", syck_load("'12'")==='12');
t("utf8", syck_load("'Привет'")==='Привет');
foreach(['685230','+685,230','02472256','0x,0A,74,AE','190:20:30'] as $s) t("int $s", syck_load($s)===685230);
t("hex", syck_load('0xF00D')===0xF00D); t("oct", syck_load('07654321')===07654321);
t("f1", syck_load('99.0')===99.0); t("f2", syck_load('!float 99')===99.0); t("f3", syck_load('190:20:30.15')===6.8523015e+5);
t("e1", syck_load('1.0e+1')===10.0); t("e2", syck_load('1.0e-1')===0.1);
foreach(['.inf','.Inf','.INF'] as $s) t("inf $s", syck_load($s)===INF);
foreach(['-.inf','-.Inf','-.INF'] as $s) t("-inf $s", syck_load($s)===-INF);
foreach(['.nan','.NaN','.NAN'] as $s) t("nan $s", is_nan(syck_load($s)));
foreach(["2001-12-15T02:59:43.1Z","2001-12-14t21:59:43.10-05:00","2001-12-14 21:59:43.10 -05","2002-12-14","!php/object::Datetime 2002-12-14"] as $s) t("ts $s", syck_load($s) instanceof DateTime);
t("arr0", syck_load('[]')===[]); t("arr", syck_load('[a, b, c]')===['a','b','c']); t("phparr", syck_load('!php/array []')===[]);
t("ao0", syck_load('!php/array::ArrayObject []') == new ArrayObject());
t("ao", syck_load('!php/array::ArrayObject [1, 2, 3]') == new ArrayObject([1,2,3]));
foreach(['!php/array::SomeClass []','!php/array::NoSuchClass []','!php/hash::SomeClass {}','!php/hash::NoSuchClass {}','!bool maybe',"a: [b","- *nope"] as $s) { try { syck_load($s); t("exc $s", false);} catch(SyckException $e){ t("exc", true);} }
t("h0", syck_load('{}')===[]); t("h1", syck_load('{0: a, 1: b, 2: c}')===['a','b','c']);
t("hu", syck_load('{"привет": "мир"}')===['привет'=>'мир']);
t("ho", syck_load('!php/hash::ArrayObject {a: 1, b: 2, 3: 3, 4: d, e: 5}') == new ArrayObject(['a'=>1,'b'=>2,3=>3,4=>'d','e'=>5]));
$o = syck_load('!php/object::MySerializable teststring'); t("ser", $o instanceof MySerializable && $o->test()==='teststring');
$a = syck_load("---\ndefine: &p\n   - 1\n   - 2\nreference: *p\n"); t("alias", $a['define']===$a['reference'] && $a['define']===[1,2]);
$m = syck_load("base: &b {x: 1, y: 2}\nd:\n  <<: *b\n  y: 3\n"); t("merge", $m['d']==['x'=>1,'y'=>3]);
// dump round trips
$vals = [ ['qq'=>null], ['a','b','c','d'], array_flip(range(1,1000)), ['test','a'=>'test2','test3'], [-1=>'test',-2=>'test2',0=>'test3'],
  '73,123', "Lorem ipsum dolor sit amet,\nUt enim ad minim veniam, quis\nDuis aute irure dolor.", range(1,10000), 1.5, 0.1, 1e100, -3.0, true, false, null, 42, "yes", "~", "", " lead", "trail ", "a: b", "- x", "#c", "multi\n\nline\n", "\n", "tab\there", "quote\"s'", "Привет",
  ['a'=>['b'=>['c'=>[1,2,['d'=>null]]]], 'e'=>[], 'f'=>[[]], 'true'=>'false', 10=>'x'], [INF, -INF], ["k"=>"v\nw"] ];
foreach ($vals as $i=>$v) { $y = syck_dump($v); $r = syck_load($y); t("rt $i: ".substr($y,0,60), $r===$v); }
t("nan rt", is_nan(syck_load(syck_dump(NAN))));
$d = new DateTime('2020-02-03 04:05:06', new DateTimeZone('UTC')); $r = syck_load(syck_dump($d)); t("date rt ".syck_dump($d), $r instanceof DateTime && $r->format('U')===$d->format('U'));
$s = new MySerializable('some string'); $r = syck_load(syck_dump($s)); t("ser rt ".syck_dump($s), $r == $s);
$rec = [1]; $rec[] = &$rec; t("recursive", is_string(syck_dump($rec)));
t("obj", syck_load(syck_dump(['a'=>new SomeClass, 'b'=>1])) === ['a'=>null,'b'=>1]);
echo $bad ? "failed $bad" : "passed";
?>
--EXPECT--
passed
