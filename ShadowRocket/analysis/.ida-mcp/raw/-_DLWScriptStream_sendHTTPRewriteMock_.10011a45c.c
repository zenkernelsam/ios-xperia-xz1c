// -[DLWScriptStream sendHTTPRewriteMock] @ 0x10011a45c
void __cdecl -[DLWScriptStream sendHTTPRewriteMock](DLWScriptStream *self, SEL a2)
{
  id v3; // x20
  DLWHTTPMessage *requestMessage; // x0
  __int64 v5; // x1
  void *v6; // x21
  id v7; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage messageData](self->_requestMessage, "messageData"));
  requestMessage = self->_requestMessage;
  self->_requestMessage = 0;
  objc_release(requestMessage);
  v6 = (void *)objc_opt_new(&OBJC_CLASS___DLWRuleResult, v5);
  objc_msgSend(v6, "setValue:", 0);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTPRewriteSet mockRule](self->_httpRewriteSet, "mockRule"));
  objc_msgSend(v6, "setRule:", v7);
  objc_release(v7);
  -[DLWScriptStream logRecordWithResult:](self, "logRecordWithResult:", v6);
  -[DLWScriptStream setScriptBlock:](self, "setScriptBlock:", 0);
  -[DLWScriptStream setRequestDraining:](
    self,
    "setRequestDraining:",
    (unsigned int)-[DLWScriptStream isRequestCompleted](self, "isRequestCompleted") ^ 1);
  -[DLWScriptStream writeLocalWithEarlyData:](self, "writeLocalWithEarlyData:", v3);
  -[DLWScriptStream resumeLocalRead](self, "resumeLocalRead");
  objc_release(v6);
  objc_release(v3);
}
