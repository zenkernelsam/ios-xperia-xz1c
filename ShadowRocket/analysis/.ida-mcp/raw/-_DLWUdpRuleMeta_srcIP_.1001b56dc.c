// -[DLWUdpRuleMeta srcIP] @ 0x1001b56dc
NSString *__cdecl -[DLWUdpRuleMeta srcIP](DLWUdpRuleMeta *self, SEL a2)
{
  NSString *srcIP; // x0
  unsigned int v4; // w20
  char *v5; // x0
  __int128 *v6; // x1
  int v7; // w0
  socklen_t v8; // w3
  NSString *v9; // x0
  NSString *v10; // x8
  __int128 v12; // [xsp+0h] [xbp-60h] BYREF
  char v13[46]; // [xsp+1Ah] [xbp-46h] BYREF

  srcIP = self->_srcIP;
  if ( !srcIP )
  {
    if ( self->_packet )
    {
      v4 = -[NSData isIPv6Packet](self->_packet, "isIPv6Packet");
      v5 = -[NSData bytes](self->_packet, "bytes");
      if ( v4 )
      {
        v12 = *(_OWORD *)(v5 + 8);
        if ( !(_QWORD)v12 && (DWORD2(v12) == 0xFFFF || DWORD2(v12) == -65536) )
        {
          v6 = (__int128 *)((unsigned __int64)&v12 | 0xC);
          v7 = 2;
        }
        else
        {
          v6 = &v12;
          v7 = 30;
        }
        v8 = 46;
      }
      else
      {
        v6 = (__int128 *)(v5 + 12);
        v7 = 2;
        v8 = 16;
      }
      inet_ntop(v7, v6, v13, v8);
      v9 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v13));
      v10 = self->_srcIP;
      self->_srcIP = v9;
      srcIP = v10;
    }
    else
    {
      self->_srcIP = (NSString *)CFSTR("127.0.0.1");
    }
    objc_release(srcIP);
    srcIP = self->_srcIP;
  }
  return objc_autoreleaseReturnValue(objc_retain(srcIP));
}
