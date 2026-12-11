#pragma once

#include <string>
#include <memory>
#include <restinio/all.hpp>
#include <json_dto/pub.hpp>
#include <cstdint>
#include <map>
#include <restinio/websocket/websocket.hpp>
#include "../Hider/inc/gameStatus.h"

class gemmerController;

namespace rr = restinio::router;
using router_t = rr::express_router_t<>;

//websocket 
namespace rws = restinio::websocket::basic;
using ws_registry_t = std::map< std::uint64_t, rws::ws_handle_t >;

class RouterHandler; // forward declaration 

class GameHandler {
public:
    explicit GameHandler(gameStatus& status, gemmerController& controller);

    restinio::request_handling_status_t on_gamestart(
        const restinio::request_handle_t& req,
        rr::route_params_t params);

    restinio::request_handling_status_t on_gamestatus(
        const restinio::request_handle_t& req,
        rr::route_params_t params) const;

    void run();

    // websocket 
   //  auto on_live_update();
   restinio::request_handling_status_t on_live_update(
    const restinio::request_handle_t& req,
    rr::route_params_t params);

    // sendMessage(); - KAN EVT GØRES PRIVATE!!
    void sendMessage(const std::string& message);

   
     // send ENTEN afstand data ELLER found besked
    void sendData(double data);
    void sendData(const std::string& message);

    // GAMMEL MED  struct 
    // void sendData(GameStateAndData data);

private:
        // web socket
    ws_registry_t m_registry;

    // til sendData på event loop??
    restinio::asio_ns::io_context m_ioContext;

    // venner med router pga run()
    friend class RouterHandler;

    gameStatus& m_status;
    gemmerController& m_controller;

    static std::string to_string(gameStatus::Status status);

    template<typename RESP>
    static RESP init_resp(RESP resp)
    {
        resp.append_header(
            "Content-Type", "application/json; charset=utf-8");
        return resp;
    }
};

class RouterHandler{
    public:
        explicit RouterHandler(GameHandler& gameHandler);
        void run();
    
    private: 
        std::unique_ptr<router_t> make_router();
        GameHandler& m_gameHandler;
};
