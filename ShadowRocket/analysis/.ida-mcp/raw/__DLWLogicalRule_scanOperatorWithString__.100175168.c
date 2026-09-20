// +[DLWLogicalRule scanOperatorWithString:] @ 0x100175168
unsigned __int64 __cdecl +[DLWLogicalRule scanOperatorWithString:](id a1, SEL a2, id a3)
{
  id v3; // x19
  unsigned __int64 v4; // x20

  v3 = objc_retain(a3);
  if ( objc_msgSend(v3, "length") )
  {
    v4 = 0;
    while ( (unsigned int)objc_msgSend(v3, "characterAtIndex:", v4) != 44 )
    {
      if ( ++v4 >= (unsigned __int64)objc_msgSend(v3, "length") )
        goto LABEL_5;
    }
  }
  else
  {
LABEL_5:
    v4 = 0x7FFFFFFFFFFFFFFFLL;
  }
  objc_release(v3);
  return v4;
}
