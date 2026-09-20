// -[NSDictionary unsignedShortValueForKey:] @ 0x100236624
unsigned __int16 __cdecl -[NSDictionary unsignedShortValueForKey:](NSDictionary *self, SEL a2, id a3)
{
  id v3; // x0
  void *v4; // x19
  unsigned __int16 v5; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKey:](self, "objectForKey:", a3));
  v4 = v3;
  if ( v3 )
    v5 = (unsigned __int16)objc_msgSend(v3, "unsignedShortValue");
  else
    v5 = 0;
  objc_release(v4);
  return v5;
}
