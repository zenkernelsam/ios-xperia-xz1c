// -[DLWMitmItem parseNidWithString:] @ 0x1000d5b9c
int __cdecl -[DLWMitmItem parseNidWithString:](DLWMitmItem *self, SEL a2, id a3)
{
  id v3; // x19
  int v4; // w20

  v3 = objc_retain(a3);
  if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("PBE-SHA1-RC2-40")) & 1) == 0 )
  {
    if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("PBE-SHA1-RC2-128")) & 1) != 0 )
    {
      v4 = 148;
      goto LABEL_10;
    }
    if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("PBE-SHA1-3DES")) & 1) != 0 )
    {
      v4 = 146;
      goto LABEL_10;
    }
    if ( (unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("AES-256-CBC"))
      && (unsigned int)sub_10051E77C(2, 18, 0, 0) )
    {
      v4 = 427;
      goto LABEL_10;
    }
  }
  v4 = 149;
LABEL_10:
  objc_release(v3);
  return v4;
}
