// -[DLWXHTTPSession downloadAddressFromCurrentAddressWithPort:] @ 0x10005c58c size=0x94
id __cdecl -[DLWXHTTPSession downloadAddressFromCurrentAddressWithPort:](
        DLWXHTTPSession *self,
        SEL a2,
        unsigned __int16 a3)
{
  unsigned int v3; // w20
  id v4; // x21
  void *v5; // x19
  _WORD *v6; // x0
  int v7; // w8
  bool v8; // zf
  id v9; // x20

  v3 = a3;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession address](self, "address"));
  v5 = objc_msgSend(v4, "mutableCopy");
  objc_release(v4);
  if ( objc_msgSend(v5, "length")
    && ((v6 = objc_msgSend(objc_retainAutorelease(v5), "mutableBytes"), v7 = *((unsigned __int8 *)v6 + 1), v7 != 30)
      ? (v8 = v7 == 2)
      : (v8 = 1),
        v8) )
  {
    v6[1] = __rev16(v3);
    v9 = objc_retain(v5);
  }
  else
  {
    v9 = 0;
  }
  objc_release(v5);
  return objc_autoreleaseReturnValue(v9);
}