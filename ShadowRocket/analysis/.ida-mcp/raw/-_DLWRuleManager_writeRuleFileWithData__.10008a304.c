// -[DLWRuleManager writeRuleFileWithData:] @ 0x10008a304
void __cdecl -[DLWRuleManager writeRuleFileWithData:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x20
  NSString *v5; // x21
  NSString *v6; // x20

  v4 = objc_retain(a3);
  -[DLWRuleManager setDb:](self, "setDb:", 0);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager path](self, "path"));
  objc_msgSend(v4, "writeToFile:atomically:", v5, 1);
  objc_release(v4);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager fileName](self, "fileName"));
  -[DLWRuleManager loadWithFileName:](self, "loadWithFileName:", v6);
  objc_release(v6);
}
