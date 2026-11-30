#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <poll.h>

#include "snake.h"
#include "snake_key_bindings.h"
#include "snake_presenter.h"

#include "render_api.h"
#include "render_factory.h"

#include "input_api.h"
#include "input_factory.h"

#define DEBUG_ON
#include "debug.h"

#define TICK_MS		2000
#define FRAME_MS	30

static long now_ms() {
	struct timespec tp;
	clock_gettime(CLOCK_MONOTONIC, &tp);
	return tp.tv_sec * 1000 + tp.tv_nsec / 1000000;
}



int main() {

	// 1. Preparo un array con un solo elemento (stdin)
	struct pollfd fds[1]; //TODO meglio farlo gestire dal input?
	fds[0].fd = STDIN_FILENO;	// monitoro stdin
	fds[0].events = POLLIN;		// voglio sapere quando ci sono dati in lettura
	fds[0].revents = 0;			// verrà riempito da poll()

	RenderAPI render = render_create(RENDER_TERMINAL);
	InputApi input = input_factory_create(INPUT_TERMINAL);

	render.init();//TODO meglio farlo gestire dal presenter?
	input.init();
	render.clean_screen();

	SNK_GAME_STATE gamestate = snk_init();		//new
	snk_pres_init(&render, &gamestate);			//new

	long next_frame = now_ms() + FRAME_MS;
	long next_tick = now_ms() + TICK_MS;
	SNAKE_CMD pending_cmd = SNK_CMD_NONE;

	while (1) {
		long now = now_ms();
		long next = next_frame < next_tick ? next_frame : next_tick;
		long timeout = next > now ? (next - now) : 0;

		int ret = poll(fds, 1, timeout);
		now = now_ms();

		DEBUG1s1ld("time: ", now);
		DEBUG1s1i("poll return val=", ret);

		if (ret > 0) {
			INPUT_KEY_API key = input.get_key();
			SNAKE_CMD cmd = snake_key_bindings[key];
			if(cmd != SNK_CMD_NONE) pending_cmd = cmd;
			if (key == KEY_API_Q) {			//quit
				DEBUG1s("quit");
				break;
			}
		} else if (ret == 0) {
			DEBUG1s("timeout");
		} else if (ret == -1){
			DEBUG1s("error");
		}

		if(now >= next_tick){
			snk_update(&gamestate, pending_cmd);
			pending_cmd = SNK_CMD_NONE;
			next_tick = now + TICK_MS;
		}


		if(now >= next_frame){
			snk_pres_rend(&gamestate);
			next_frame = now + FRAME_MS;
		}


	}

	//render2.cleanup();
	render.cleanup();
	input.restore();
	return 0;
}

