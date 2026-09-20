// -[DLWHTTPRewriteSet addRule:] @ 0x1001d7364
void __cdecl -[DLWHTTPRewriteSet addRule:](DLWHTTPRewriteSet *self, SEL a2, id a3)
{
  id v4; // x20

  v4 = objc_retain(a3);
  self->_requestHeaderCount += (unsigned __int64)objc_msgSend(v4, "requestHeaderCount");
  self->_responseHeaderCount += (unsigned __int64)objc_msgSend(v4, "responseHeaderCount");
  self->_requestBodyCount += (unsigned __int64)objc_msgSend(v4, "requestBodyCount");
  self->_responseBodyCount += (unsigned __int64)objc_msgSend(v4, "responseBodyCount");
  -[NSMutableArray addObject:](self->_rules, "addObject:", v4);
  objc_release(v4);
}
