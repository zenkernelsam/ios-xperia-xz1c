// -[DLWVmessBackend backendReadData:state:] @ 0x1000d14b0 size=0x15c
id __cdecl -[DLWVmessBackend backendReadData:state:](DLWVmessBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  id v6; // x22
  id v7; // x20
  unsigned __int8 v8; // w22
  unsigned int v9; // w0
  unsigned int v10; // w22
  unsigned int v11; // w0
  signed __int64 v12; // x8
  DLWWSBackend *v13; // x21
  unsigned int v14; // w22

  v6 = objc_retain(a3);
  if ( (-[DLWBackend flags](self, "flags") & 0x400) != 0 )
  {
    v12 = 0;
    v7 = v6;
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backendParseData:](self, "backendParseData:", v6));
    objc_release(v6);
    if ( (-[DLWBackend flags](self, "flags") & 0x80) != 0 )
    {
      v12 = 18;
    }
    else if ( (-[DLWBackend flags](self, "flags") & 0x100) != 0 )
    {
      v12 = 2;
    }
    else
    {
      v8 = (unsigned __int8)-[DLWBackend flags](self, "flags");
      v9 = -[DLWBackend flags](self, "flags");
      if ( (v8 & 1) != 0 )
      {
        v12 = (v9 >> 9) & 1;
      }
      else
      {
        if ( (v9 & 0x20) == 0 )
        {
          v10 = -[DLWBackend flags](self, "flags");
          v11 = -[DLWBackend flags](self, "flags");
          if ( (v10 & 0x40000) != 0 )
          {
            if ( (v11 & 4) != 0 && (-[DLWBackend flags](self, "flags") & 2) == 0 )
              goto LABEL_19;
          }
          else if ( (v11 & 0x1000000) != 0 && (-[DLWBackend flags](self, "flags") & 0x8000000) == 0 )
          {
            -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x8000000);
LABEL_19:
            v12 = 4;
            goto LABEL_21;
          }
          v12 = 0;
          goto LABEL_21;
        }
        v13 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backend](self, "backend"));
        v14 = -[DLWWSBackend headerReceived](v13, "headerReceived");
        objc_release(v13);
        v12 = 4;
        if ( !v14 )
          v12 = 0;
      }
    }
  }
LABEL_21:
  *a4 = v12;
  objc_release(objc_retainAutoreleaseReturnValue(v7));
  return v7;
}