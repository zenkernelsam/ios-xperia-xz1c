// -[DLWScriptJSCEngine evaluate] @ 0x100103e5c
bool __cdecl -[DLWScriptJSCEngine evaluate](DLWScriptJSCEngine *self, SEL a2)
{
  DLWScriptItem *v3; // x21
  NSString *v4; // x19
  DLWScriptItem *v5; // x21
  NSString *v6; // x22
  NSString *v7; // x21
  JSContext *v8; // x20
  JSValue *v9; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine script](self, "script"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem jsvar](v3, "jsvar"));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine script](self, "script"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem code](v5, "code"));
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("var window = this, global = this; var $persistentStore = { write: function(data, key) { return $store.write(data, key || $script.file); }, read: function(key) { return $store.read(key || $script.file); }, all: function() { return $store.all(); }, clear: function() { return $store.clear(); } };\n function setTimeout(func, delay){var args = Array.from(arguments).slice(2);return $scheduler.addTimeoutTask(func, delay, args);}; function setInterval(func, delay){var args = Array.from(arguments).slice(2);return $scheduler.addIntervalTask(func, delay, args);}; function clearTimeout(a){return $scheduler.removeTask(a);}; function clearInterval(a){return $scheduler.removeTask(a);}; var $object = $%@; function $done(result){ if (!$object.finished) { if (result && result != $object) { for (var key in result) { if (Object.prototype.hasOwnProperty.call(result, key)) { var value = result[key]; $object[key] = value; } } } $block($object); } else { console.log(\"$done is only called once\"); } };\n \n%@;\n\n true;"),
           v4,
           v6));
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptJSCEngine context](self, "context"));
  v9 = objc_retainAutoreleasedReturnValue(-[JSContext evaluateScript:](v8, "evaluateScript:", v7));
  objc_release(v8);
  LOBYTE(v8) = -[JSValue isBoolean](v9, "isBoolean");
  objc_release(v9);
  objc_release(v7);
  objc_release(v4);
  return (char)v8;
}
