
#include "Game.h"
#include "Tile.h"
#include <iostream>

Game::Game(sf::RenderWindow& game_window) : window(game_window)
{
}

Game::~Game()
{
    delete join_button;
    delete host_button;
    delete font;
}

bool Game::init()
{
    board = std::make_shared<Board>(window);
    board->init();

    font = new sf::Font();
    if (!font->openFromFile("../Data/Fonts/OpenSans-Bold.ttf"))
    {
        std::cerr << "Failed to load font" << std::endl;
        delete font;
        font = nullptr;
        return false;
    }

    host_button = new sf::Text(*font, "Host Game", 30);
    host_button->setFillColor(sf::Color::White);
    host_button->setPosition({900, 70});

    join_button = new sf::Text(*font, "Join Game", 30);
    join_button->setFillColor(sf::Color::White);
    join_button->setPosition({900, 200});
    /*chat_title = new sf::Text(*font, "CHAT", 30);
    chat_title->setFillColor(sf::Color::White);
    chat_title->setPosition({ 1000, 450 });
    recent_chat = new sf::Text(*font, "new chat", 30);
    recent_chat->setFillColor(sf::Color::White);
    recent_chat->setPosition({ 1000, 500 });*/

    game_state = MENU;

    return true;
}

void Game::update(float dt)
{
    std::vector<Move> moves = board->update();
    if(!moves.empty()){
        if(server != nullptr){
            sf::Packet packet = server->packData("", moves.back().origin, moves.back().destination);
            server->send_move(packet);
        }
        else if(client != nullptr){
            sf::Packet packet = client->packData("", moves.back().origin, moves.back().destination);
            client->send_move(packet);
        }
    }
    
}

void Game::render()
{
    board->render(); 
    window.draw(*host_button);
    window.draw(*join_button); 
    //window.draw(*chat_title);
    //window.draw(*recent_chat);
}

void Game::mouseButtonPressed(const sf::Event::MouseButtonPressed* event)
{
    board->mouseButtonPressed(event);
    if(game_state == MENU){
        if(host_button->getGlobalBounds().contains(sf::Vector2f(event->position))){
            board->setPlayerNumber(0);
            game_state = HOSTING;
            //recent_chat->setString("Creating server, hosting");
            std::cout << "Creating server, hosting" << std::endl;
            server = std::make_unique<Server>(board);
            server->init();
            std::thread server_thread([&]() {
                server->run();
            });
           server_thread.detach();
        }
        else if(join_button->getGlobalBounds().contains(sf::Vector2f(event->position))){
            board->setPlayerNumber(1);
            game_state = JOINING;
            //recent_chat->setString("Connecting to server");
            std::cout << "Connecting to server" << std::endl;
            client = std::make_unique<Client>(board);
            if (client->connect()) {
                std::thread client_thread([&]() {
                    client->run();
            });
            client_thread.detach();
            }
        }
    }
}

void Game::mouseButtonReleased(const sf::Event::MouseButtonReleased* event)
{
    board->mouseButtonReleased(event);    
}

void Game::keyPressed(const sf::Event::KeyPressed* event)
{

}

void Game::keyReleased(const sf::Event::KeyReleased* event)
{

}

void Game::mouseMoved(const sf::Event::MouseMoved* event)
{
    board->mouseMoved(event);
}

void Game::setChatWindow(const sf::String& text) {
    //recent_chat->setString(text);
}




