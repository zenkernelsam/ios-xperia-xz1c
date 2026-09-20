// -[DLWHTTPParserContext parseAndModify] @ 0x10001ac2c
void __cdecl -[DLWHTTPParserContext parseAndModify](DLWHTTPParserContext *self, SEL a2)
{
  NSData *v3; // x20

  if ( -[DLWHTTPParserContext parseForRewrite](self, "parseForRewrite") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParserContext originalData](self, "originalData"));
    -[DLWHTTPParserContext applyModificationsToData:](self, "applyModificationsToData:", v3);
    objc_release(v3);
  }
}
