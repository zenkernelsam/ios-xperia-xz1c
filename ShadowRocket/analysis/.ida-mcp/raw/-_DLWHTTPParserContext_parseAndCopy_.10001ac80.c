// -[DLWHTTPParserContext parseAndCopy] @ 0x10001ac80
id __cdecl -[DLWHTTPParserContext parseAndCopy](DLWHTTPParserContext *self, SEL a2)
{
  unsigned int v3; // w21
  NSData *v4; // x0
  NSData *v5; // x20
  NSData *v6; // x21

  v3 = -[DLWHTTPParserContext parseForRewrite](self, "parseForRewrite");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParserContext originalData](self, "originalData"));
  v5 = v4;
  if ( v3 )
  {
    v6 = (NSData *)-[NSData mutableCopy](v4, "mutableCopy");
    objc_release(v5);
    -[DLWHTTPParserContext applyModificationsToData:](self, "applyModificationsToData:", v6);
    v5 = v6;
  }
  return objc_autoreleaseReturnValue(v5);
}
