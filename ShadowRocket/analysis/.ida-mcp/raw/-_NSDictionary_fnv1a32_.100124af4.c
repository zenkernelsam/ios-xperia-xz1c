// -[NSDictionary fnv1a32] @ 0x100124af4
unsigned int __cdecl -[NSDictionary fnv1a32](NSDictionary *self, SEL a2)
{
  NSString *v2; // x19
  unsigned int v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[NSDictionary description](self, "description"));
  v3 = -[NSString fnv1a32](v2, "fnv1a32");
  objc_release(v2);
  return v3;
}
