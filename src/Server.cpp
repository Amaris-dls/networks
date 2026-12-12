#include <iostream>
#include "Server.h"

Server::Server(std::shared_ptr<Board> _board) : board(_board) {
}

void Server::init() {

	if (listener == nullptr) {
		listener = std::make_unique<sf::TcpListener>();
	}
	if (listener->listen(53000) != sf::Socket::Status::Done) {
		std::cout << "couldnt bind listener to port 53" << std::endl;
	}
    
}
sf::Packet Server::packData(std::string _string, sf::Vector2f _origin, sf::Vector2f _destination) const {
    sf::Packet packet;
    packet << _string << _origin.x << _origin.y << _destination.x << _destination.y;
    return packet;
}

void Server::unpackData(sf::Packet _packet, std::string& _string, sf::Vector2f& _origin, sf::Vector2f& _destination) {
    _packet >> _string >> _origin.x >> _origin.y >> _destination.x >> _destination.y;
}

void Server::run() {
    // Start a thread to handle input from the server console
    std::thread input_thread([&] {input(); });
    input_thread.detach();
    while (running) {
        sf::TcpSocket& c_sock = *connections.emplace_back(std::make_unique<sf::TcpSocket>());

        if (listener->accept(c_sock) != sf::Socket::Status::Done) {
            connections.pop_back();
            std::cout << "connection failed on server side" << std::endl;
            continue;
        }
        std::cout << "client connected @ " <<c_sock.getRemotePort() << std::endl;
        //set up threads to listen to connected sockets constructed inside the workers vector
        workers.emplace_back([&]{
            listen(c_sock);
            std::cout << "disconnect detected" << std::endl;
            std::lock_guard<std::mutex> lck(mutex); // guard access to connection vector
            for(int i = 0; i < connections.size(); i++){
                if(connections[i]->getRemotePort() == c_sock.getRemotePort()){
                    connections.erase(std::next(connections.begin(), i));
                    break;
                }
            }
        });
    }

}

void Server::input(){
    while(running){
        std::string str;
        std::getline(std::cin, str);
        std::cin.clear();
        std::lock_guard<std::mutex> lck(mutex);
        sf::Packet packet = packData(str);
        for(std::unique_ptr<sf::TcpSocket>& connection : connections){
            //connection->send(reinterpret_cast<char*>(str.data()), str.length());
            connection->send(packet);
        }
    }
}

void Server::listen(sf::TcpSocket& c_socket){
    bool continue_receiving = true;
    //char data[1028];
    //std::size_t received;
    while(continue_receiving){
        sf::Packet packet;
        sf::Socket::Status status = c_socket.receive(packet);
        //sf::Socket::Status status = c_socket.receive(data, 1028, received);
        if(status == sf::Socket::Status::Disconnected){
            continue_receiving = false;
            std::cout << "Disconnected" << std::endl;
        }
        else if(status == sf::Socket::Status::Done){
            std::string string;
            sf::Vector2f origin;
            sf::Vector2f destination;
            unpackData(packet, string, origin, destination);
            if(string.length() > 0){
                std::cout << string << std::endl;
            }
            if(origin.x >= 0 && origin.y >=0 && destination.x >= 0 && destination.y >= 0){
                std::lock_guard<std::mutex> lck(mutex);
                board->moveByCoords(origin, destination);
            }
            if(string.length() > 0 || origin.x >= 0 && origin.y && destination.x >= 0 && destination.y >= 0){
                relay(string, origin, destination, c_socket);
            }
        }
        //if(received < 1028){ data[received] = '\0'; }
        //relay(data, c_socket);
        //std::cout << reinterpret_cast<char*>(data) << std::endl;
    }
}

void Server::relay(std::string buffer, sf::Vector2f _origin, sf::Vector2f _destination, sf::TcpSocket& c_socket){
    sf::Packet packet = packData(buffer, _origin, _destination);
    //char* message = reinterpret_cast<char*>(buffer.data());
    std::lock_guard<std::mutex> lck(mutex);
    for(std::unique_ptr<sf::TcpSocket>& connection : connections){
        if(connection->getRemotePort() != c_socket.getRemotePort()){
            connection->send(packet);
        }
    }
}
void Server::send_move(sf::Packet& packet){
    std::lock_guard<std::mutex> lock(mutex);
    for(const auto& connection : connections){
        connection->send(packet);
    }
}