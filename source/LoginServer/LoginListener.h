#pragma once

#include "../common/Log.h"

template <typename Listener, typename Log>
bool OpenLoginListener(Listener& listener, int16 port, Log log) {
	if (!listener.Open(port)) {
		log(INIT__ERROR, 0, "Init", "Failed to open port %i.", port);
		return false;
	}
	if (listener.listen_ip_address)
		log(INIT__INFO, 0, "Init", "Login server listening on %s port %i", listener.listen_ip_address, port);
	else
		log(INIT__INFO, 0, "Init", "Login server listening on port %i", port);
	return true;
}
