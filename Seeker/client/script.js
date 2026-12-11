
const soegerUrl = "http://172.16.15.2:9000";
const websocketUrl = "ws://172.16.15.2:9000/chat";

let socket = null;
let reconnectTimer = null;
let gameIsFound = false;
let startRequestRunning = false;
let playAgainChoiceSent = false;

const foundTimes = [];


async function sendClientEvent(eventName) {
    const response = await fetch(`${soegerUrl}/client/${eventName}`, {
        method: "POST"
    });
    if (response.status !== 204) {
        throw new Error(`Klienten svarede med HTTP ${response.status}`);
    }
    console.log("lokal klienthændelse sendt:", eventName);
}


function connectWebSocket() {                                        // Connect to WebSocket server
    if (socket && (socket.readyState === WebSocket.OPEN
        || socket.readyState === WebSocket.CONNECTING)) {
        return;                                                     // Already connected or connecting
    }
    console.log("Connecting to WebSocket:", websocketUrl);
    socket = new WebSocket(websocketUrl);

    socket.addEventListener("open", function () {
        console.log("WebSocket connected");
        socket.send("connected to hider");
    });

    socket.addEventListener("message", function (message) {
        const text = String(message.data).trim();

        // til fejlsøgning, ser hvad browser modtager
        console.log("WebSocket message received:", JSON.stringify(text)
        );

        const distanceField = document.getElementById("distance");

        const distanceLine = document.getElementById("distanceLine");

        const winMessage = document.getElementById("winMessage");

        const playAgainPrompt = document.getElementById("playAgainPrompt");

        if (text == "Spillet starter nu") {
            gameIsFound = false;

            document.getElementById("startButton").hidden = true;
            winMessage.hidden = true;
            playAgainPrompt.hidden = true;
            distanceField.textContent = "-";
            distanceLine.hidden = false;

            /*
            sendClientEvent("game-started")
                .catch(function(error) 
                {
                    console.error("Kunne ikke melde spilstart:", error);
                    document.getElementById("startButton").hidden = false;
                });
            */

            return;
        }

        if (text == "FOUND") {
            console.log("FOUND er modtaget af browseren");

            gameIsFound = true;

            playAgainChoiceSent = false;
            distanceLine.hidden = true;
            winMessage.hidden = true;

            getFoundTime()
                .then(function (seconds) {
                    winMessage.textContent = `FUNDET paa ${seconds.toFixed(1)} sekunder!`;
                    foundTimes.push(seconds);
                    winMessage.hidden = false;
                    playAgainPrompt.hidden = false;
                })
                .catch(function (error) {
                    console.error("Kunne ikke hente tiden:", error);
                });
            return;
        }

        const distance = Number(text);
        if (!gameIsFound && text !== "" && Number.isFinite(distance)) {
            distanceField.textContent = Number(text).toFixed(2) + " meter";

            return;
        }

        console.warn("Uventet WebSocket-besked modtaget:", JSON.stringify(text));
    });

    // Connection established
    socket.addEventListener("close", function (event) {
        console.warn("WebSocket connection closed:", event.code, event.reason);

        socket = null;
        clearTimeout(reconnectTimer);

        reconnectTimer = setTimeout(connectWebSocket, 1500); // Attempt to reconnect
    });

    socket.addEventListener("error", function (error) {
        console.error("WebSocket error:", error);
    });
}

// POST startGame
async function requestGameStart() {
    if (!socket || socket.readyState !== WebSocket.OPEN) {
        throw new Error("Websocket forbindelsen er ikke klar")
    }
    if (startRequestRunning) {
        return;
    }
    startRequestRunning = true;
    try {
        const response = await fetch(`${soegerUrl}/gamestart`, { method: "POST" });
        if (response.status !== 204) {
            throw new Error("Spilstart svarede med HTTP ${response.status}");
        }
        console.log("Spilstart er bekræftet");
    }
    finally {
        startRequestRunning = false;
    }
}


async function startGame() {
    try {
        await requestGameStart();
        document.getElementById("startButton").hidden = true;
    }
    catch (error) {
        console.error("Fejl ved spilstart:", error);
        alert(
            "Spillet kunne ikke startes. " + "kontroller forbindelse og prøv igen."
        );
    }
}

async function playAgain() {
    if (playAgainChoiceSent) {
        return;
    }

    playAgainChoiceSent = true;
    hidePlayAgainPrompt()

    try {
        if (!socket || socket.readyState !== WebSocket.OPEN) {
            throw new Error("WebSocket-forbindelsen er ikke klar");
        }
        socket.send("PLAY_AGAIN");
        await sendClientEvent("play-again");
    } catch (error) {
        playAgainChoiceSent = false;
        console.error("Kunne ikke sende spil igen:", error);
        document.getElementById("playAgainPrompt").hidden = false;

    }
}

async function stopPlaying() {
    if (playAgainChoiceSent) {
        return;
    }
    playAgainChoiceSent = true;
    hidePlayAgainPrompt();
    try {
        if (!socket || socket.readyState !== WebSocket.OPEN) {
            throw new Error("WebSocket-forbindelsen er ikke klar");
        }
        socket.send("STOP_PLAYING");
        await sendClientEvent("stop-playing");
        const tider = foundTimes
            .map((tid, index) => `<li>Runde ${index + 1}: ${tid.toFixed(1)} sekunder</li>`)
            .join("");
        document.body.innerHTML = `<h1>Tak for at spille med!</h1>
            <ol>${tider}</ol>`;
    }
    catch (error) {
        playAgainChoiceSent = false;
        console.error("kunne ikke stoppe spillet:", error);

        winMessage.hidden = true;
        document.getElementById("playAgainPrompt").hidden = false;

        console.error(
            "Kunne ikke stoppe spillet:",
            error
        );
    }
}

function hidePlayAgainPrompt() {
    document.getElementById("playAgainPrompt").hidden = true;
}

async function getFoundTime() {
    const response = await fetch(
        `${soegerUrl}/client/found`,
        {
            method: "POST"
        }
    );

    if (response.status !== 200) {
        throw new Error(
            `FOUND svarede med HTTP ${response.status}`
        );
    }

    return Number(await response.text());
}
