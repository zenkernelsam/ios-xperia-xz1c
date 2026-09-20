// -[NSString isFakeIp] @ 0x100124f2c
bool __cdecl -[NSString isFakeIp](NSString *self, SEL a2)
{
  int v3; // w19
  _DWORD *v4; // x0
  _DWORD *v7; // x0
  __int64 v8; // [xsp+8h] [xbp-28h] BYREF
  __int64 v9; // [xsp+10h] [xbp-20h]
  int v10; // [xsp+1Ch] [xbp-14h] BYREF

  v10 = 0;
  if ( inet_pton(2, -[NSString UTF8String](objc_retainAutorelease(self), "UTF8String"), &v10) == 1 )
  {
    v3 = v10;
    v4 = (_DWORD *)sub_100045F34();
    return (v4[1] & v3) == *v4;
  }
  else
  {
    v8 = 0;
    v9 = 0;
    if ( inet_pton(30, -[NSString UTF8String](objc_retainAutorelease(self), "UTF8String"), &v8) != 1 )
      return 0;
    v7 = (_DWORD *)sub_100045F34();
    if ( v8 || (_DWORD)v9 != 0xFFFF && (_DWORD)v9 != -65536 )
      return 0;
    return (v7[1] & HIDWORD(v9)) == *v7;
  }
}
