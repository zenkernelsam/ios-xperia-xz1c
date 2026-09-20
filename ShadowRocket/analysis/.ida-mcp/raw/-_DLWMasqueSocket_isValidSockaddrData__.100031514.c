// -[DLWMasqueSocket isValidSockaddrData:] @ 0x100031514
bool __cdecl -[DLWMasqueSocket isValidSockaddrData:](DLWMasqueSocket *self, SEL a2, id a3)
{
  id v3; // x19
  int v4; // w8
  unsigned __int64 v5; // x20
  bool v6; // w20

  v3 = objc_retain(a3);
  if ( (unsigned __int64)objc_msgSend(v3, "length") >= 0x10 )
  {
    v4 = *((unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v3), "bytes") + 1);
    if ( v4 == 2 )
    {
      v5 = 15;
      goto LABEL_7;
    }
    if ( v4 == 30 )
    {
      v5 = 27;
LABEL_7:
      v6 = (unsigned __int64)objc_msgSend(v3, "length") > v5;
      goto LABEL_8;
    }
  }
  v6 = 0;
LABEL_8:
  objc_release(v3);
  return v6;
}
