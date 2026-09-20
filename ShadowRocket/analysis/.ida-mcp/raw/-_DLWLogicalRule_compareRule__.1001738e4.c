// -[DLWLogicalRule compareRule:] @ 0x1001738e4
signed __int64 __cdecl -[DLWLogicalRule compareRule:](DLWLogicalRule *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned int v5; // w21
  signed __int64 v6; // x20
  unsigned int v7; // w20

  v4 = objc_retain(a3);
  v5 = -[DLWLogicalRule order](self, "order");
  if ( v5 <= (unsigned int)objc_msgSend(v4, "order") )
  {
    v7 = -[DLWLogicalRule order](self, "order");
    if ( v7 >= (unsigned int)objc_msgSend(v4, "order") )
      v6 = 0;
    else
      v6 = -1;
  }
  else
  {
    v6 = 1;
  }
  objc_release(v4);
  return v6;
}
