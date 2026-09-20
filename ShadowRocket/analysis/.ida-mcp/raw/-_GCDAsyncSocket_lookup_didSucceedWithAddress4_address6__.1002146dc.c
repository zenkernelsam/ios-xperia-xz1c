// -[GCDAsyncSocket lookup:didSucceedWithAddress4:address6:] @ 0x1002146dc
void __cdecl -[GCDAsyncSocket lookup:didSucceedWithAddress4:address6:](
        GCDAsyncSocket *self,
        SEL a2,
        int a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x0
  void *v10; // x20
  unsigned __int16 config; // w8
  const __CFString *v12; // x2
  id v13; // x22
  unsigned __int8 v14; // w23
  id v15; // [xsp+8h] [xbp-38h] BYREF

  v8 = objc_retain(a4);
  v9 = objc_retain(a5);
  v10 = v9;
  if ( self->stateIndex == a3 )
  {
    config = self->config;
    if ( v9 || (config & 1) == 0 )
    {
      if ( v8 || (config & 2) == 0 )
      {
        v15 = 0;
        v14 = -[GCDAsyncSocket connectWithAddress4:address6:error:](
                self,
                "connectWithAddress4:address6:error:",
                v8,
                v9,
                &v15);
        v13 = objc_retain(v15);
        if ( (v14 & 1) != 0 )
          goto LABEL_10;
        goto LABEL_9;
      }
      v12 = CFSTR("IPv6 has been disabled and DNS lookup found no IPv4 address.");
    }
    else
    {
      v12 = CFSTR("IPv4 has been disabled and DNS lookup found no IPv6 address.");
    }
    v13 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket otherError:](self, "otherError:", v12));
LABEL_9:
    -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v13);
LABEL_10:
    objc_release(v13);
  }
  objc_release(v10);
  objc_release(v8);
}
