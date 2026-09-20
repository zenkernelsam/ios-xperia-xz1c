// -[FMSimpleTokenizer nextTokenForCursor:] @ 0x10023f504
bool __cdecl -[FMSimpleTokenizer nextTokenForCursor:](FMSimpleTokenizer *self, SEL a2, FMTokenizerCursor *a3)
{
  __CFString *var3; // x20
  __CFStringTokenizer *var4; // x23
  CFStringTokenizerTokenType Token; // x19
  $0AC6E346AE4835514AAA8AC86D8F4844 CurrentTokenRange; // kr00_16
  __CFString *var1; // x23
  const char *CStringPtr; // x0
  __int64 v11; // x23
  CFIndex v12; // x25
  __int64 v13; // x26
  __int64 v14; // x9
  CFIndex v15; // x8
  UniChar *v16; // x8
  UniChar v17; // w8
  CFIndex v18; // x10
  CFIndex v20; // x10
  __int64 v21; // x11
  unsigned __int64 v22; // x9
  CFIndex v23; // x12
  UniChar chars; // [xsp+Eh] [xbp-112h] BYREF
  UniChar buffer[64]; // [xsp+10h] [xbp-110h] BYREF
  __CFString *v27; // [xsp+90h] [xbp-90h]
  const UniChar *CharactersPtr; // [xsp+98h] [xbp-88h]
  const char *v29; // [xsp+A0h] [xbp-80h]
  $0AC6E346AE4835514AAA8AC86D8F4844 v30; // [xsp+A8h] [xbp-78h]
  CFIndex v31; // [xsp+B8h] [xbp-68h]
  CFIndex v32; // [xsp+C0h] [xbp-60h]
  CFRange v33; // 0:x1.16
  CFRange v34; // 0:x1.16

  var3 = a3->var3;
  var4 = (__CFStringTokenizer *)a3->var4;
  Token = CFStringTokenizerAdvanceToNextToken(var4);
  if ( Token )
  {
    CurrentTokenRange = ($0AC6E346AE4835514AAA8AC86D8F4844)CFStringTokenizerGetCurrentTokenRange(var4);
    a3->var2 = CurrentTokenRange;
    var1 = a3->var1;
    v27 = var1;
    v30 = CurrentTokenRange;
    CharactersPtr = CFStringGetCharactersPtr(var1);
    if ( CharactersPtr )
      CStringPtr = 0;
    else
      CStringPtr = CFStringGetCStringPtr(var1, 0x600u);
    v29 = CStringPtr;
    v31 = 0;
    v32 = 0;
    v33.length = CFStringGetLength(var3);
    v33.location = 0;
    CFStringDelete(var3, v33);
    if ( a3->var2.var1 >= 1 )
    {
      v11 = 0;
      v12 = 0;
      v13 = 64;
      do
      {
        if ( (unsigned __int64)v12 >= 4 )
          v14 = 4;
        else
          v14 = v12;
        v15 = v30.var1;
        if ( v30.var1 <= v12 )
        {
          v17 = 0;
        }
        else
        {
          if ( CharactersPtr )
          {
            v16 = (UniChar *)&CharactersPtr[v30.var0];
          }
          else
          {
            if ( v29 )
            {
              v17 = v29[v30.var0 + v12];
              goto LABEL_15;
            }
            v18 = v31;
            if ( v32 <= v12 || v31 > v12 )
            {
              v20 = v12 - v14;
              v21 = v14 + v11;
              v22 = v13 - v14;
              v23 = v20 + 64;
              if ( (unsigned __int64)(v20 + 64) >= v30.var1 )
                v23 = v30.var1;
              v31 = v20;
              v32 = v23;
              if ( v30.var1 >= v22 )
                v15 = v22;
              v34.location = v30.var0 + v20;
              v34.length = v15 + v21;
              CFStringGetCharacters(v27, v34, buffer);
              v18 = v31;
            }
            v16 = &buffer[-v18];
          }
          v17 = v16[v12];
        }
LABEL_15:
        chars = v17;
        CFStringAppendCharacters(var3, &chars, 1);
        ++v12;
        --v11;
        ++v13;
      }
      while ( a3->var2.var1 > v12 );
    }
    CFStringLowercase(var3, self->m_locale);
  }
  return Token == 0;
}
