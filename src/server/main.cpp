#include <iostream>
#include "net/Server.hpp"
#include "manager/UserManager.hpp"
#include "manager/ProjectManager.hpp"
#include "manager/ChatManager.hpp"
#include "state/ServerState.hpp"
#include "dispatcher/MessageDispatcher.hpp"

int main() {
    try {
        ServerState state;
        UserManager userManager(state);
        ProjectManager projectManager(state);
        ChatManager chatManager(state);
        MessageDispatcher dispatcher(userManager, projectManager, chatManager);
        
        Server server(8080, dispatcher);
        
        server.run(); 
    }
    catch (const std::exception& e) {
        std::cerr << "Server Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}