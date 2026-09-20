// -[FMStopWordTokenizer nextTokenForCursor:] @ 0x10023f85c
bool __cdecl -[FMStopWordTokenizer nextTokenForCursor:](FMStopWordTokenizer *self, SEL a2, FMTokenizerCursor *a3)
{
  unsigned __int8 v5; // w22
  int HasSuffix; // w0
  unsigned int v7; // w21
  NSSet *v8; // x22

  v5 = (unsigned __int8)-[FMTokenizerDelegate nextTokenForCursor:](self->m_baseTokenizer, "nextTokenForCursor:");
  HasSuffix = CFStringHasSuffix(a3->var1, CFSTR("*"));
  LOBYTE(v7) = (HasSuffix == 0) | v5;
  if ( !HasSuffix && (v5 & 1) == 0 )
  {
    do
    {
      v8 = objc_retainAutoreleasedReturnValue(-[FMStopWordTokenizer words](self, "words"));
      v7 = -[NSSet containsObject:](v8, "containsObject:", a3->var3);
      objc_release(v8);
    }
    while ( v7
         && !(unsigned int)-[FMTokenizerDelegate nextTokenForCursor:](self->m_baseTokenizer, "nextTokenForCursor:", a3) );
  }
  return v7 & 1;
}
