// -[FMTextOffsets enumerateWithBlock:] @ 0x10023b6c8
void __cdecl -[FMTextOffsets enumerateWithBlock:](FMTextOffsets *self, SEL a2, id a3)
{
  id v4; // x19
  const char *v5; // x20
  int i; // [xsp+34h] [xbp-5Ch] BYREF
  unsigned int v7; // [xsp+38h] [xbp-58h] BYREF
  unsigned int v8; // [xsp+3Ch] [xbp-54h] BYREF
  unsigned int v9; // [xsp+40h] [xbp-50h] BYREF
  unsigned int v10; // [xsp+44h] [xbp-4Ch] BYREF

  v4 = objc_retain(a3);
  v5 = -[NSString UTF8String](self->_rawOffsets, "UTF8String");
  for ( i = 0; sscanf(v5, "%u %u %u %u%n", &v7, &v8, &v9, &v10, &i) == 4; v5 += i )
    (*((void (__fastcall **)(id, _QWORD, _QWORD, _QWORD, _QWORD))v4 + 2))(v4, v7, v8, v9, v10);
  objc_release(v4);
}
