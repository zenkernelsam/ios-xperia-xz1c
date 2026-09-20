// -[DLWScriptStream rejectTLSData] @ 0x1000bd090
id __cdecl -[DLWScriptStream rejectTLSData](DLWScriptStream *self, SEL a2)
{
  _DWORD v3[2]; // [xsp+8h] [xbp-8h] BYREF

  *(_DWORD *)((char *)v3 + 3) = 721551872;
  v3[0] = 66325;
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v3, 7)));
}
