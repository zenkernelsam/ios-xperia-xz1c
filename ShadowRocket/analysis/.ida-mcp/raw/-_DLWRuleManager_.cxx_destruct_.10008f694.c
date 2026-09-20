// -[DLWRuleManager .cxx_destruct] @ 0x10008f694
void __cdecl -[DLWRuleManager .cxx_destruct](DLWRuleManager *self, SEL a2)
{
  objc_storeStrong((id *)&self->_routingResult, 0);
  objc_storeStrong((id *)&self->_dstPortMap, 0);
  objc_storeStrong((id *)&self->_asns, 0);
  objc_storeStrong((id *)&self->_geoips, 0);
  objc_storeStrong((id *)&self->_general, 0);
  objc_storeStrong((id *)&self->_lowPowerSystemDomainTrie, 0);
  objc_storeStrong((id *)&self->_domainWildcards, 0);
  objc_storeStrong((id *)&self->_userAgents, 0);
  objc_storeStrong((id *)&self->_httpRewriteManager, 0);
  objc_storeStrong((id *)&self->_urlRewrites, 0);
  objc_storeStrong((id *)&self->_proxies, 0);
  objc_storeStrong((id *)&self->_policyGroups, 0);
  objc_storeStrong((id *)&self->_scripts, 0);
  objc_storeStrong((id *)&self->_udpWhitelist, 0);
  objc_storeStrong((id *)&self->_hijackDnsSet, 0);
  objc_storeStrong((id *)&self->_httpHostsTrie, 0);
  objc_storeStrong((id *)&self->_mitmTrie, 0);
  objc_storeStrong((id *)&self->_alwaysRealIPTrie, 0);
  objc_storeStrong((id *)&self->_hostTrie, 0);
  objc_storeStrong((id *)&self->_asnMmdb, 0);
  objc_storeStrong((id *)&self->_mmdb, 0);
  objc_storeStrong((id *)&self->_db, 0);
  objc_storeStrong((id *)&self->_trieRule, 0);
  objc_storeStrong((id *)&self->_path, 0);
  objc_storeStrong((id *)&self->_fileName, 0);
  objc_storeStrong((id *)&self->_IPv6VIF, 0);
  objc_storeStrong((id *)&self->_IPv6PoberServer, 0);
  objc_storeStrong((id *)&self->_DNSServers, 0);
  objc_storeStrong((id *)&self->_proxyDNSServers, 0);
  objc_storeStrong((id *)&self->_fallbackDNSServers, 0);
  objc_storeStrong((id *)&self->_directDNSServers, 0);
  objc_storeStrong((id *)&self->_assigningDNSServers, 0);
  objc_storeStrong((id *)&self->_logicalRules, 0);
  objc_storeStrong((id *)&self->_state, 0);
  objc_storeStrong((id *)&self->_mitm, 0);
  objc_storeStrong((id *)&self->_lock, 0);
  objc_storeStrong((id *)&self->_udpPolicyNotSupportedBehaviour, 0);
  objc_storeStrong((id *)&self->_proxyTestUdp, 0);
  objc_storeStrong((id *)&self->_proxyTestUrl, 0);
  objc_storeStrong((id *)&self->_stunResponseIpv6, 0);
  objc_storeStrong((id *)&self->_stunResponseIp, 0);
}
