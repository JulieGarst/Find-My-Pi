#include "server.h"
#include "../Hider/inc/gemmerController.h"

#include <iostream>
#include <functional>
#include <memory>
#include <string>
#include <thread>  //Vi laver server thread så vi ikke sidder fast i run()

// Gemmer
// Med HTTP

// construktor gem referencer til status
GameHandler::GameHandler(gameStatus& status, gemmerController& controller)
        : m_status{status}, m_controller{controller}
    {}

// Konverter enum til string
std::string GameHandler::to_string(gameStatus::Status status)
{
    switch (status) {
        case gameStatus::Status::INACTIVE: return "Inactive";
        case gameStatus::Status::RUNNING:  return "Running";
        case gameStatus::Status::FOUND:    return "Found";
        default:                          return "unknown";
    }
}

// using traits (bruges af run() og websocket (on live update))
using traits_t = restinio::traits_t<
        restinio::asio_timer_manager_t,
        restinio::single_threaded_ostream_logger_t,
        router_t>;

RouterHandler::RouterHandler(GameHandler& gameHandler) : m_gameHandler{gameHandler} 
{}
void GameHandler::run(){
    RouterHandler routerHandler{*this};
    routerHandler.run();
}

void RouterHandler::run()
{
    restinio::run(
        m_gameHandler.m_ioContext,
        restinio::on_this_thread<traits_t>()
            .address("0.0.0.0")
            .port(9000)
            .request_handler(make_router())
    );
}

// ON GAME START FUNCTION
restinio::request_handling_status_t GameHandler::on_gamestart( 
    const restinio::request_handle_t& req,rr::route_params_t params)
{
    if (m_status.getStatus() != gameStatus::Status::RUNNING)                // Start ikke et nyt spil, hvis der allerede kører et
    {
        std::thread([this]() {
            m_controller.startGame();                                       // kalder startgame function i gemmercontroller.cpp 

        }).detach();
    }
    sendMessage("Spillet starter nu");                                      // tekst via websocket til søgere forbundet til /chat
    auto resp = req->create_response(restinio::status_no_content());        // HTTP svar 
    return resp.done();
}

// Router
std::unique_ptr<router_t> RouterHandler::make_router()
{
    auto router = std::make_unique<router_t>();
    auto by = [&](auto method) 
    {
        using namespace std::placeholders;
        return std::bind(method, &m_gameHandler, _1, _2);
    };
    router->http_post(
        "/gamestart", by(&GameHandler::on_gamestart));

    // web socket 
    router->http_get(
        "/chat", by(&GameHandler::on_live_update));

    // Hvis ingen route matcher
    router->non_matched_request_handler([](auto req) 
    {
        return req->create_response(restinio::status_not_found())
            .connection_close()
            .done();
    });
    return router;
}

// ON LIVE UPDATE FUNCTION
// kan sættes til at sende afstand hvert 2. sek eller lignende. 
restinio::request_handling_status_t GameHandler::on_live_update(
    const restinio::request_handle_t& req, rr::route_params_t params)
{
    if (restinio::http_connection_header_t::upgrade == req->header().connection()) 
	    {
			// wsh står for WebSocket handle, og repræsentere den enklete forbindelse
			auto wsh = rws::upgrade<traits_t> (*req, rws::activation_t::immediate,[ this ](auto wsh, auto m) 
			{
                // alm. text fra browser 
                if(rws::opcode_t::text_frame == m->opcode()) {
                    const std::string text{m->payload()};
                    std::cout << "WebSocket modtog: " << text << "\n";
                    if (text == "PLAY_AGAIN"){
                        std::cout << "Spilleren valgte spil igen \n";
                        m_controller.setPlayAgain(true);
                    } else if (text == "STOP_PLAYING") {
                        std::cout << "Spilleren valgte: stop spil\n";
                         m_controller.setPlayAgain(false);
                    } else {
                        wsh->send_message(*m);                                      // andre beskeder sende bare tilbage 
                    }
                }                                                                   // binær eller ws frames sende tilbage
				else if ( rws::opcode_t::binary_frame == m->opcode() 
					|| rws::opcode_t::continuation_frame == m->opcode()) 
				{
					wsh->send_message(*m);  // det her "ekkoer"
				} 
				else if (rws::opcode_t::ping_frame == m->opcode())
				{
					auto resp = *m;
					resp.set_opcode(rws::opcode_t::pong_frame); // check wether connection is alive, when a ping fram is reveiced 
					wsh->send_message(resp);
				}
				else if (rws::opcode_t::connection_close_frame == m->opcode())
				{
                    std::cout << "WebSoxket forbindelsen blev lukket\n";
					m_registry.erase(wsh->connection_id());
				}
			});

			m_registry.emplace(wsh->connection_id(), wsh);                      // gemmer  forbindelse til den nye søger
            std::cout << "Ny WebSocket forbindelse registreret\n";
			return restinio::request_accepted();
	    }

	return restinio::request_rejected();
}

void GameHandler::sendData(double data) {                           // send ny distance 
    restinio::asio_ns::post(m_ioContext, [this, data]() {
        sendMessage(std::to_string(data));
    });
}
void GameHandler::sendData(const std::string& message)              // send string beskeder 
{
    restinio::asio_ns::post(m_ioContext, [this, message]() {
        sendMessage(message);
    });
}

void GameHandler::sendMessage(const std::string& message)
{ 

    for(const auto& [id, wsh] : m_registry)                                                //Loop through all connected clients and send the message to each one
    {
		wsh->send_message(rws::final_frame, rws::opcode_t::text_frame, message);
	}
}
