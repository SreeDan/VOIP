#include <iostream>
#include <thread>
#include <vector>
#include <boost/asio.hpp>
#include <boost/asio/ssl/context.hpp>

// --- NEW INCLUDE ---
#include "AudioCodec.h"

#include "AudioDevice.h"
#include "voice.pb.h"
#include "crypto/IdentityManager.h"
#include "node/MeshNode.h"

int main(int argc, char* argv[]) {
    // Usage Check
    if (argc < 4) {
        std::cerr << "Usage: ./VoiceApp <tcp_port> <udp_port> <my_peer_id> [target_peer_id] [target_ip] [target_port]\n";
        return 1;
    }

    int tcp_port = std::stoi(argv[1]);
    int udp_port = std::stoi(argv[2]);
    std::string my_id = argv[3];
    std::string target_id = (argc > 4) ? argv[4] : "";
    std::string target_ip = (argc > 5) ? argv[5] : "127.0.0.1";
    int target_tcp_port   = (argc > 6) ? std::stoi(argv[6]) : 0;

    // 1. Initialize Network Components
    boost::asio::io_context ioc;
    auto ssl_ctx = std::make_shared<boost::asio::ssl::context>(boost::asio::ssl::context::tls);
    std::shared_ptr<IdentityManager> identity = std::make_unique<IdentityManager>();

    auto node = std::make_shared<MeshNode>(
        ioc, tcp_port, udp_port, my_id,
        ssl_ctx, identity,
        false
    );

    // --- NEW: Initialize Audio Codec ---
    // 24kHz Sample Rate, 1 Channel (Mono)
    auto codec = std::make_shared<AudioCodec>(24000, 1);

    // 2. Start Network FIRST
    node->start();

    // Launch IO Context in a background thread
    std::thread network_thread([&ioc](){
        ioc.run();
    });

    // 3. Connect to Peer (if sender)
    if (!target_id.empty()) {
        int port_to_connect = (target_tcp_port != 0) ? target_tcp_port : 8080;
        std::cout << "[Network] Connecting to " << target_ip << ":" << port_to_connect << "...\n";
        std::this_thread::sleep_for(std::chrono::seconds(1));
        node->connect(target_ip, port_to_connect);
    }

    // 4. Initialize Audio Device
    AudioDevice audio;
    std::cout << "[Audio] Initialized. 24kHz Sample Rate.\n";

    // --- RECEIVE PATH (Decode) ---
    // We capture 'codec' to use it for decompression
    node->on<mesh::voice::AudioFrame, mesh::voice::AudioFrame>(
        [&audio, codec](const std::string& from, const mesh::voice::AudioFrame& msg, auto reply) {

            // 1. Decode (Opus -> PCM)
            // 'msg.pcm_data()' now contains compressed bytes
            std::vector<char> pcm = codec->decode(msg.pcm_data());

            // 2. Queue for playback
            if (!pcm.empty()) {
                // Convert vector back to string for AudioDevice (or update AudioDevice to take vector)
                audio.queue_audio(std::string(pcm.begin(), pcm.end()));
            }
        }
    );

    // 5. Start Audio Capture (Send Path)
    std::thread audio_thread([&audio, &node, target_id, codec]() {
        if (!target_id.empty()) {
            std::cout << "[Voice] Talking to " << target_id << "...\n";

            // --- SEND PATH (Encode) ---
            audio.start([node, target_id, codec](std::vector<char> pcm_data) {

                // 1. Encode (PCM -> Opus)
                std::string compressed_audio = codec->encode(pcm_data);

                // If encoding failed or produced no data, skip sending
                if (compressed_audio.empty()) return;

                // Debug: Print savings
                // std::cout << "Mic: " << pcm_data.size() << " -> " << compressed_audio.size() << " bytes\n";

                mesh::voice::AudioFrame msg;
                // We reuse the 'pcm_data' field to store the compressed bytes
                msg.set_pcm_data(compressed_audio);

                node->send_message(target_id, msg, mesh::TransportProtocol::UDP);
            });
        } else {
            std::cout << "[Voice] Listening mode...\n";
            audio.start([](auto){ /* Do nothing with recorded data */ });
        }
    });

    // 6. Keep Main Thread Alive
    if (network_thread.joinable()) network_thread.join();
    if (audio_thread.joinable()) audio_thread.join();

    return 0;
}