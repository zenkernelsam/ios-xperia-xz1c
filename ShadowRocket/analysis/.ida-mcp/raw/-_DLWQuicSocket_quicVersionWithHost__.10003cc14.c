// -[DLWQuicSocket quicVersionWithHost:] @ 0x10003cc14
unsigned int __cdecl -[DLWQuicSocket quicVersionWithHost:](DLWQuicSocket *self, SEL a2, id a3)
{
  id v4; // x20
  id v5; // x21
  void *v6; // x19
  unsigned int v7; // w20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket quicVersions](self, "quicVersions"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectForKeyedSubscript:", v4));
  objc_release(v4);
  objc_release(v5);
  if ( v6 )
    v7 = (unsigned int)objc_msgSend(v6, "unsignedIntValue");
  else
    v7 = 1;
  objc_release(v6);
  return v7;
}
