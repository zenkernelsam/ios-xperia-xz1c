// -[DLWHTTP2ProxyMessage unzipBody] @ 0x1000f55d4
id __cdecl -[DLWHTTP2ProxyMessage unzipBody](DLWHTTP2ProxyMessage *self, SEL a2)
{
  void *v3; // x0
  void *v4; // x19
  NSData *v5; // x21
  NSData *v6; // x20
  NSData *v7; // x0
  NSData **p_body; // x22
  NSMutableArray *rawHeaders; // x0

  -[DLWHTTP2ProxyMessage generateHeaders](self, "generateHeaders");
  v3 = objc_retainAutoreleasedReturnValue(
         -[NSMutableDictionary objectForKeyedSubscript:](
           self->_headers,
           "objectForKeyedSubscript:",
           CFSTR("content-encoding")));
  v4 = v3;
  if ( v3 )
  {
    if ( objc_msgSend(v3, "caseInsensitiveCompare:", CFSTR("gzip")) )
    {
      if ( objc_msgSend(v4, "caseInsensitiveCompare:", CFSTR("br")) )
      {
        if ( objc_msgSend(v4, "caseInsensitiveCompare:", CFSTR("zstd")) )
        {
          if ( objc_msgSend(v4, "caseInsensitiveCompare:", CFSTR("deflate"))
            && objc_msgSend(v4, "caseInsensitiveCompare:", CFSTR("deflate-raw")) )
          {
            v5 = 0;
            goto LABEL_16;
          }
          v7 = (NSData *)objc_retainAutoreleasedReturnValue(-[NSData zipDecompressed](self->_body, "zipDecompressed"));
        }
        else
        {
          v7 = (NSData *)objc_retainAutoreleasedReturnValue(-[NSData zstdDecompressed](self->_body, "zstdDecompressed"));
        }
      }
      else
      {
        v7 = (NSData *)objc_retainAutoreleasedReturnValue(-[NSData brotliDecompressed](self->_body, "brotliDecompressed"));
      }
    }
    else
    {
      v7 = (NSData *)objc_retainAutoreleasedReturnValue(-[NSData gzipDecompressed](self->_body, "gzipDecompressed"));
    }
    v5 = v7;
    if ( v7 )
    {
      p_body = &self->_body;
      if ( self->_body != v7 )
      {
        objc_storeStrong((id *)&self->_body, v7);
        -[NSMutableDictionary removeObjectForKey:](self->_headers, "removeObjectForKey:", CFSTR("content-encoding"));
        rawHeaders = self->_rawHeaders;
        self->_rawHeaders = 0;
        objc_release(rawHeaders);
LABEL_17:
        v6 = objc_retain(*p_body);
        objc_release(v5);
        goto LABEL_18;
      }
    }
LABEL_16:
    p_body = &self->_body;
    goto LABEL_17;
  }
  v6 = objc_retain(self->_body);
LABEL_18:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
