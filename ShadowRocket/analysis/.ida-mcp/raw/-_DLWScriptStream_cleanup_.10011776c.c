// -[DLWScriptStream cleanup] @ 0x10011776c
void __cdecl -[DLWScriptStream cleanup](DLWScriptStream *self, SEL a2)
{
  DLWHTTPMessage *requestMessage; // x0
  DLWHTTPMessage *responseMessage; // x0
  DLWScriptItem *requestScript; // x0
  DLWScriptItem *responseScript; // x0
  DLWURLChangeDetector *urlDetector; // x0
  DLWHTTPParser *httpParser; // x0
  DLWHTTPRewriteSet *httpRewriteSet; // x0
  NSDictionary *requestHeaders; // x0

  -[DLWScriptStream detachWeakReferences](self, "detachWeakReferences");
  -[DLWScriptStream cancelPendingScriptEvaluation](self, "cancelPendingScriptEvaluation");
  requestMessage = self->_requestMessage;
  self->_requestMessage = 0;
  objc_release(requestMessage);
  responseMessage = self->_responseMessage;
  self->_responseMessage = 0;
  objc_release(responseMessage);
  requestScript = self->_requestScript;
  self->_requestScript = 0;
  objc_release(requestScript);
  responseScript = self->_responseScript;
  self->_responseScript = 0;
  objc_release(responseScript);
  urlDetector = self->_urlDetector;
  self->_urlDetector = 0;
  objc_release(urlDetector);
  httpParser = self->_httpParser;
  self->_httpParser = 0;
  objc_release(httpParser);
  httpRewriteSet = self->_httpRewriteSet;
  self->_httpRewriteSet = 0;
  objc_release(httpRewriteSet);
  requestHeaders = self->_requestHeaders;
  self->_requestHeaders = 0;
  objc_release(requestHeaders);
}
