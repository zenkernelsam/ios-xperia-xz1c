// -[DLWScriptJSCEngine createJSContext] @ 0x100103aec
id __cdecl -[DLWScriptJSCEngine createJSContext](DLWScriptJSCEngine *self, SEL a2)
{
  void *v3; // x20
  NSString *v4; // x19
  __int64 v5; // x1
  void *v6; // x19
  id v7; // x0

  v3 = (void *)objc_opt_new(&OBJC_CLASS___JSContext, a2);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine uuid](self, "uuid"));
  objc_msgSend(v3, "setName:", v4);
  objc_release(v4);
  objc_msgSend(v3, "setExceptionHandler:", &stru_10071BA30);
  v6 = (void *)objc_opt_new(&OBJC_CLASS___DLWScriptJSCBridge, v5);
  objc_msgSend(v3, "setObject:forKeyedSubscript:", v6, CFSTR("$native"));
  objc_release(v6);
  objc_msgSend(v3, "setObject:forKeyedSubscript:", &stru_10071BA70, CFSTR("$block"));
  v7 = objc_unsafeClaimAutoreleasedReturnValue(
         objc_msgSend(
           v3,
           "evaluateScript:",
           CFSTR("(function(global) { function installLazy(name, factory) { Object.defineProperty(global, name, { configurable: true, enumerable: true, get: function() { var value = factory(); Object.defineProperty(global, name, { value: value, writable: true, configurable: true, enumerable: true }); return value; } }); } installLazy('console', function() { var bridge = $native.makeConsole(); return { log: function() { return bridge.log(Array.from(arguments)); } }; }); installLazy('$notification', function() { var bridge = $native.makeNotification(); return { post: function(titleOrOptions, subtitle, body, link, silent) { return bridge.post(titleOrOptions, subtitle, body, link, silent); } }; }); installLazy('$utils', function() { return $native.makeUtils(); }); installLazy('$rocket', function() { return $native.makeRocket(); }); installLazy('$Shadowrocket', function() { return global.$rocket; }); installLazy('$scheduler', function() { return $native.makeScheduler(); }); installLazy('$store', function() { return $native.makeStore(); }); installLazy('$httpClient', function() { return $native.makeHttpClient(); }); installLazy('$network', function() { return $native.makeNetwork(); }); installLazy('$environment', function() { return $native.makeEnvironment(); }); installLazy('$httpAPI', function() { var bridge = $native.makeHttpAPI(); return function(method, path, params, callback) { return bridge.call(method, path, params, callback); }; }); })(this);")));
  return objc_autoreleaseReturnValue(v3);
}
