// -[GCDSSLFragment initWithDict:socket:queue:] @ 0x100236670
GCDSSLFragment *__cdecl -[GCDSSLFragment initWithDict:socket:queue:](GCDSSLFragment *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  char *v11; // x22
  unsigned int v12; // w0
  GCDSSLFragment *v13; // x23
  objc_super v15; // [xsp+0h] [xbp-40h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v15.receiver = self;
  v15.super_class = (Class)&OBJC_CLASS___GCDSSLFragment;
  v11 = -[GCDSSLFragment init](&v15, "init");
  if ( v11 )
  {
    v12 = (unsigned int)objc_msgSend(v8, "unsignedShortValueForKey:", CFSTR("PacketsEnd"));
    *((_WORD *)v11 + 16) = v12;
    if ( !v12 )
    {
      v13 = 0;
      goto LABEL_6;
    }
    *((_QWORD *)v11 + 1) = v9;
    objc_storeStrong((id *)v11 + 6, a5);
    *((_WORD *)v11 + 11) = (unsigned __int16)objc_msgSend(v8, "unsignedShortValueForKey:", CFSTR("LengthMin"));
    *((_WORD *)v11 + 12) = (unsigned __int16)objc_msgSend(v8, "unsignedShortValueForKey:", CFSTR("LengthMax"));
    *((_WORD *)v11 + 13) = (unsigned __int16)objc_msgSend(v8, "unsignedShortValueForKey:", CFSTR("IntervalMin"));
    *((_WORD *)v11 + 14) = (unsigned __int16)objc_msgSend(v8, "unsignedShortValueForKey:", CFSTR("IntervalMax"));
    *(_DWORD *)(v11 + 30) = 0x10000;
  }
  v13 = objc_retain(v11);
LABEL_6:
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  objc_release(v11);
  return v13;
}
