// -[DLWRuleManager reloadRouting] @ 0x1000886d8
void __cdecl -[DLWRuleManager reloadRouting](DLWRuleManager *self, SEL a2)
{
  id v2; // x19
  NSObject *v3; // x20
  void *v4; // x20
  __int64 v5; // x1
  void *v6; // x21
  void *v7; // x22
  NSObject *v8; // x22

  v2 = objc_retainAutoreleasedReturnValue((id)sub_100086B80(self, a2));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "reloadLock"));
  dispatch_semaphore_wait(v3, 0xFFFFFFFFFFFFFFFFLL);
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "currentManager"));
  v6 = (void *)objc_opt_new(&OBJC_CLASS___DLWRuleResult, v5);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "routingResult"));
  objc_msgSend(v6, "setValue:", objc_msgSend(v7, "value"));
  objc_release(v7);
  objc_msgSend(v4, "setRoutingResult:", v6);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "reloadLock"));
  dispatch_semaphore_signal(v8);
  objc_release(v8);
  objc_release(v6);
  objc_release(v4);
  objc_release(v2);
}
