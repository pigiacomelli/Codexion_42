/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle_internal.h                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pgiacome <pgiacome@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/20 10:00:00 by pgiacome          #+#    #+#             */
/*   Updated: 2026/12/02 10:12:05 by pgiacome         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef DONGLE_INTERNAL_H
# define DONGLE_INTERNAL_H

# include "codexion.h"

int	dongle_prepare_request(t_request *request, t_coder *coder);
int	dongle_enqueue_request(t_coder *coder, t_dongle *dongle,
		t_request *request);
int	dongle_timed_wait(t_dongle *dongle);
int	dongle_pair_is_ready(t_coder *coder, t_request *request);
int	dongle_wait_for_request(t_coder *coder, t_dongle *dongle,
		t_request *request);

#endif
