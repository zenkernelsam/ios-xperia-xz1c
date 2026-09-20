// -[DLWServerObfsParameters initWithDictionary:obfs:] @ 0x100028b4c
DLWServerObfsParameters *__cdecl -[DLWServerObfsParameters initWithDictionary:obfs:](
        DLWServerObfsParameters *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  id v7; // x22
  DLWServerObfsParameters *v8; // x0
  DLWServerObfsParameters *v9; // x21

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = -[DLWServerObfsParameters init](self, "init");
  v9 = v8;
  if ( v8 )
  {
    objc_storeStrong((id *)&v8->_obfs, a4);
    -[DLWServerObfsParameters parseDictionary:](v9, "parseDictionary:", v6);
  }
  objc_release(v7);
  objc_release(v6);
  return v9;
}
